# ------------------------------------------------------------------------
# Phase 1: Build the OpenComal interpreter.
# ------------------------------------------------------------------------
FROM ubuntu

RUN apt update
RUN apt -y install make gcc bison flex libreadline-dev ncurses-dev

WORKDIR /build
COPY src /build/
# make container prepares build.h on the host. A direct Docker build
# from a fresh checkout can generate it here as well.
RUN make all test_build

# ------------------------------------------------------------------------
# Phase 2: Start a fresh container and copy only the OpenComal binary and
# some sample programs into it.
# ------------------------------------------------------------------------
FROM ubuntu
RUN apt update
RUN apt -y upgrade
RUN apt -y install libasan8 libubsan1 libncurses6 libreadline8

COPY --from=0 /bin/opencomal /opencomal/bin/
COPY --from=0 /bin/opencomal_tests /opencomal/bin/
COPY ./samples /opencomal/samples/
COPY ./doc/OpenComal.txt /opencomal/doc/
COPY ./doc/whitepaper1.txt /opencomal/doc/
COPY ./opencomalrc /root/.opencomalrc

CMD /opencomal/bin/opencomal
