# host/ — simulators for a PC / simulateurs pour PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Hyperchase image and Vectrex system ROM (not provided).
Servent à mesurer l'image et le calage de la roue sans console ; il faut **votre
propre** image de la cartouche et la ROM système (non fournies).

```
# the PiTrex driver against a model of the wheel    / le pilote PiTrex face à un modèle de la roue
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c ../core/ww3d.c \
    ../core/wheels.c ../core/intro.c ../core/font.c ../core/hle_bios.c ../core/vxm_vecx.c \
    ../core/e6809.c ../core/dlopt.c ../core/font5x7.c -lm
# run it in a folder that has vectrex/hyperchase.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: DETAIL, MARGIN=t, SNAPT=t1,t2 ... see the source)
```

`sim.c` (pictures per color sector) and `trace.c` (which cartridge instruction
drew each vector) are older bench programs; their usage is in their headers.
