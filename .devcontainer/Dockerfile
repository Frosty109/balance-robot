# Agent container: ROS 2 Jazzy, the host build tools, a pinned Claude Code and an egress firewall.
FROM ros:jazzy-ros-base

ARG USERNAME
ARG USER_HOME
ARG WORKSPACE
ARG CLAUDE_CODE_VERSION
ARG NODE_MAJOR=22

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential ninja-build git curl ca-certificates jq \
        openssh-client sudo iptables ipset dnsutils iproute2 \
    && curl -fsSL "https://deb.nodesource.com/setup_${NODE_MAJOR}.x" | bash - \
    && apt-get install -y --no-install-recommends nodejs \
    && npm install -g "@anthropic-ai/claude-code@${CLAUDE_CODE_VERSION}" \
    && rm -rf /var/lib/apt/lists/*

# The base image's "ubuntu" user holds uid 1000 and sudo; the host user takes its place, without sudo.
RUN userdel --remove ubuntu \
    && useradd --uid 1000 --create-home --home-dir "${USER_HOME}" --shell /bin/bash "${USERNAME}"

# Root-owned, so a session cannot change the firewall, the Q6A wrapper or the rules below.
COPY .devcontainer/init-firewall.sh /usr/local/bin/init-firewall.sh
COPY .devcontainer/q6a-test /usr/local/bin/q6a-test
COPY .devcontainer/q6a-agent.conf /etc/ssh/q6a-agent.conf
COPY .devcontainer/managed-settings.json /etc/claude-code/managed-settings.json
COPY .claude/hooks/arm-guard.sh /usr/local/lib/balance-car/arm-guard.sh
RUN chmod 755 /usr/local/bin/init-firewall.sh /usr/local/bin/q6a-test \
        /usr/local/lib/balance-car/arm-guard.sh \
    && chmod 644 /etc/ssh/q6a-agent.conf /etc/claude-code/managed-settings.json \
    && echo "${USERNAME} ALL=(root) NOPASSWD: /usr/local/bin/init-firewall.sh, /usr/local/bin/q6a-test" \
        > /etc/sudoers.d/agent-firewall \
    && chmod 440 /etc/sudoers.d/agent-firewall

USER ${USERNAME}

# Created here so the named volumes mounted over them start out owned by the user.
RUN mkdir -p "${USER_HOME}/.claude" "${USER_HOME}/ros_ws" \
    && ln -s "${WORKSPACE}/ros2/src" "${USER_HOME}/ros_ws/src" \
    && printf '%s\n' \
        '# Source this before colcon or ros2: `source ~/ros_ws/env.sh`' \
        'source /opt/ros/jazzy/setup.bash' \
        'if [ -f "$HOME/ros_ws/install/setup.bash" ]; then' \
        '    source "$HOME/ros_ws/install/setup.bash"' \
        'fi' \
        > "${USER_HOME}/ros_ws/env.sh"

# The Arm toolchain is mounted read-only from the host at this path, so the compiler is identical.
ENV PATH="${USER_HOME}/opt/arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-eabi/bin:${PATH}"
ENV DEVCONTAINER=true

WORKDIR ${WORKSPACE}
