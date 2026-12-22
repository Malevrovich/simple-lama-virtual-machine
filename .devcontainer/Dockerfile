FROM ocaml/opam:ubuntu-24.04-ocaml-4.14@sha256:a466a76facae8aa906428a678960504eeb8834fa518463709ebcda771197aa38

USER root
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
       clang-18 gcc-multilib libboost-dev libffi-dev libpcre2-dev m4 pkg-config \
       g++ cmake ninja-build clangd-18 clang-format-18 bear gdb libgtest-dev \
    && rm -rf /var/lib/apt/lists/*

# Match the owner of the workspace on Colima bind mounts.
ARG USER_UID=501
ARG USER_GID=20
RUN if ! getent group "${USER_GID}" >/dev/null; then \
        groupadd --gid "${USER_GID}" devcontainer; \
    fi \
    && usermod --uid "${USER_UID}" --gid "${USER_GID}" opam \
    && chown -R "${USER_UID}:${USER_GID}" /home/opam

USER opam
ENV CC=clang-18 CXX=clang++-18 OPAMJOBS=4
# Install the dependencies from Lama/Lama.opam. setup.sh builds the pinned submodule.
# Dune 3.24.2 stalled under Colima/Rosetta while building csexp.
RUN opam pin add dune 3.17.2 --yes --no-action \
    && opam install dune.3.17.2 posix-uname GT 'ostap>=0.6' conf-libffi --yes --no-depexts

ENV PATH="/home/opam/.opam/4.14/bin:${PATH}" \
    LAMA_STDLIB=/home/opam/.opam/4.14/share/Lama/x64
WORKDIR /workspaces/simple-lama-virtual-machine
# Colima may report the root of the bind mount as owned by root.
RUN git config --global --add safe.directory "$PWD"
ENTRYPOINT []
CMD ["bash"]
