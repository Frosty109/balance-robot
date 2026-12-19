#!/bin/bash
# Egress firewall for the agent container: drop everything, then allow a short list of hosts.
# Adapted from the Claude Code reference devcontainer; run as root at container start.
set -euo pipefail

readonly ADDRESS_FILE=/run/balance-car-agent/q6a.env
readonly SSH_PORT=22
readonly DNS_PORT=53
readonly HTTPS_PORT=443

# The model and sign-in: without these the container is useless, so failing to resolve one is fatal.
readonly REQUIRED_DOMAINS="
api.anthropic.com
claude.ai
claude.com
platform.claude.com
"

# VS Code's hosts for extensions installed inside the container; a miss here is only reported.
readonly OPTIONAL_DOMAINS="
marketplace.visualstudio.com
vscode.blob.core.windows.net
update.code.visualstudio.com
"

is_ipv4() {
    [[ $1 =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}$ ]]
}

is_ipv4_range() {
    [[ $1 =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}/[0-9]{1,2}$ ]]
}

# A second run would reopen the network while it resolves hosts; only a container restart reruns it.
output_policy=$(iptables -S OUTPUT | head -n 1)
if [ "$output_policy" = "-P OUTPUT DROP" ]; then
    echo "firewall: already set or closed; restart the container to run it again" >&2
    exit 1
fi

firewall_complete=no

# Runs on every exit: a run that stopped before its checks passed leaves only loopback.
close_network_unless_complete() {
    if [ "$firewall_complete" = yes ]; then
        return
    fi
    echo "firewall: stopped early; closing the network" >&2
    iptables -P OUTPUT DROP
    iptables -P INPUT DROP
    iptables -P FORWARD DROP
    iptables -F OUTPUT
    iptables -F INPUT
    iptables -A OUTPUT -o lo -j ACCEPT
    iptables -A INPUT -i lo -j ACCEPT
    if ip6tables -L >/dev/null 2>&1; then
        ip6tables -P OUTPUT DROP
        ip6tables -P INPUT DROP
        ip6tables -P FORWARD DROP
        ip6tables -F OUTPUT
        ip6tables -F INPUT
    fi
}

trap close_network_unless_complete EXIT
# A hangup or interrupt becomes an ordinary exit, so the trap above still runs.
trap 'exit 1' HUP INT TERM

# Docker's embedded resolver, when in use, depends on these NAT rules; keep them across the flush.
docker_dns_rules=$(iptables-save -t nat | grep "127\.0\.0\.11" || true)

iptables -P INPUT ACCEPT
iptables -P OUTPUT ACCEPT
iptables -F
iptables -X
iptables -t nat -F
iptables -t nat -X
ipset destroy allowed-hosts 2>/dev/null || true

if [ -n "$docker_dns_rules" ]; then
    iptables -t nat -N DOCKER_OUTPUT 2>/dev/null || true
    iptables -t nat -N DOCKER_POSTROUTING 2>/dev/null || true
    echo "$docker_dns_rules" | xargs -L 1 iptables -t nat
fi

# Everything below is resolved while the network is still open, then the door is shut.
ipset create allowed-hosts hash:net

echo "firewall: fetching GitHub ranges"
github_meta=$(curl -fsS --max-time 20 https://api.github.com/meta)
if ! echo "$github_meta" | jq -e '.web and .api and .git' >/dev/null; then
    echo "firewall: GitHub meta reply is missing its address lists" >&2
    exit 1
fi
while read -r range; do
    if is_ipv4_range "$range"; then
        ipset add -exist allowed-hosts "$range"
    fi
done < <(echo "$github_meta" | jq -r '(.web + .api + .git)[]')

# Adds every address a name resolves to; returns failure when it resolves to none.
allow_domain() {
    local domain=$1 addresses address
    addresses=$(dig +short A "$domain" | grep -E '^[0-9.]+$' || true)
    if [ -z "$addresses" ]; then
        return 1
    fi
    for address in $addresses; do
        ipset add -exist allowed-hosts "$address"
    done
    echo "firewall: allowed $domain"
}

for domain in $REQUIRED_DOMAINS; do
    if ! allow_domain "$domain"; then
        echo "firewall: could not resolve $domain" >&2
        exit 1
    fi
done

for domain in $OPTIONAL_DOMAINS; do
    if ! allow_domain "$domain"; then
        echo "firewall: skipped $domain (did not resolve)"
    fi
done

q6a_host=$(sed -n 's/^Q6A_HOST=//p' "$ADDRESS_FILE" 2>/dev/null | head -n 1 || true)

iptables -A INPUT -i lo -j ACCEPT
iptables -A OUTPUT -o lo -j ACCEPT
iptables -A INPUT -m state --state ESTABLISHED,RELATED -j ACCEPT
iptables -A OUTPUT -m state --state ESTABLISHED,RELATED -j ACCEPT

# DNS only to the resolvers Docker configured, not to any host that answers on port 53.
while read -r keyword resolver _; do
    if [ "$keyword" = nameserver ] && is_ipv4 "$resolver"; then
        iptables -A OUTPUT -p udp -d "$resolver" --dport "$DNS_PORT" -j ACCEPT
        iptables -A OUTPUT -p tcp -d "$resolver" --dport "$DNS_PORT" -j ACCEPT
    fi
done </etc/resolv.conf

# SSH leaves the container for the Q6A alone, and only from root, which is q6a-test under sudo.
if is_ipv4 "$q6a_host"; then
    iptables -A OUTPUT -p tcp -d "$q6a_host" --dport "$SSH_PORT" \
        -m owner --uid-owner root -j ACCEPT
    echo "firewall: allowed SSH to the Q6A for q6a-test"
else
    echo "firewall: no Q6A address in $ADDRESS_FILE; SSH stays closed"
fi

iptables -A OUTPUT -p tcp --dport "$HTTPS_PORT" -m set --match-set allowed-hosts dst -j ACCEPT
iptables -A OUTPUT -j REJECT --reject-with icmp-admin-prohibited

iptables -P INPUT DROP
iptables -P FORWARD DROP
iptables -P OUTPUT DROP

# The reference leaves IPv6 alone; closing it stops it being a way round the rules above.
if ip6tables -L >/dev/null 2>&1; then
    ip6tables -F
    ip6tables -A INPUT -i lo -j ACCEPT
    ip6tables -A OUTPUT -o lo -j ACCEPT
    ip6tables -P INPUT DROP
    ip6tables -P FORWARD DROP
    ip6tables -P OUTPUT DROP
fi

echo "firewall: checking"
if curl -sS --max-time 5 -o /dev/null https://example.com 2>/dev/null; then
    echo "firewall: FAILED, example.com is reachable" >&2
    exit 1
fi
if ! curl -sS --max-time 10 -o /dev/null https://api.github.com/zen; then
    echo "firewall: FAILED, api.github.com is not reachable" >&2
    exit 1
fi
if ! curl -sS --max-time 10 -o /dev/null https://api.anthropic.com; then
    echo "firewall: FAILED, api.anthropic.com is not reachable" >&2
    exit 1
fi
firewall_complete=yes
echo "firewall: up"
