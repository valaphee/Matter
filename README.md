```bash
cd ~/ncs
nix-shell
./nrfutil sdk-manager toolchain launch --ncs-version v3.4.2 --shell
cd v3.4.2
```

```bash
west zap-generate -z ~/Documents/matter/src/default_zap/template.zap
```

```bash
west build -b promicro_nrf52840/nrf52840/uf2 --no-sysbuild -d ~/Documents/matter/build ~/Documents/matter
```
