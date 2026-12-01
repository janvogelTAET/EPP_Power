# lpc804
Project for the lpc804 in module EPP.
You can use this project as a DevContainer (with Docker) or natively.

In native mode, make sure you call the 'setenv' script file prior launching VS Code to configure the environment.
As the script file is specific for your environment: make sure you check and update the content.

## Build
Project has `debug` and `release` targets, using CMake Presets. 

Configure:
```sh
cmake --list-presets
cmake --preset Debug
cmake --preset Debug --fresh
cmake --preset Release
```

Build:
```sh
cmake --build --list-presets
cmake --build --preset app-ebug
cmake --build --preset app-debug --target clean
cmake --build --preset app-release
```

## Debug with LinkServer on the Docker host

On Windows, the USB ports might not work direcly from the container. In any case, it is possible to use a remote connection.
Start LinkServer on the host with remote connections enabled:

```sh
LinkServer gdbserver --keep-alive --allow-remote LPC804:LPCXpresso804
```
The `--allow-remote` option is required because the container connects from outside the host's loopback interface.

In the DevContainer, select **LinkServer cortex-debug with Host GDB Server**.
It connects to `host.docker.internal:3333`. 

If the connection still fails:

- On the host, run `ss -ltnp 'sport = :3333'` and confirm the server is listening
  on an address reachable from Docker, not only `127.0.0.1` or `::1`.
- In the container, run `getent hosts host.docker.internal` and `ip route` to
  check the host mapping. The configured `172.17.0.1` assumes Docker's default
  bridge network.
- Check that the host firewall allows TCP port 3333 from the container's Docker
  network. Allow port 4444 as well if using the semihosting TCP service. Restrict
  access to trusted clients; do not expose the debug server to public networks.

VS Code's `forwardPorts` setting is not needed here: it forwards container
services to the host, whereas this connection goes from the container to a
service on the host.


## Measure with LinkSerer
```
LinkServer measure report -s current -t 6.0 -v auto -i 1.5
```
```
LinkServer measure gui
```