# host/ — PC simulators / Simulateurs sur PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Hyperchase image and Vectrex system ROM (not provided).
Ces programmes permettent de contrôler l'image et la synchronisation de la roue sans
console. Ils nécessitent **votre propre** ROM du jeu et celle du Vectrex (non fournies).

```
# the PiTrex driver against a model of the wheel    / le programme PiTrex avec une roue simulée
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c ../core/ww3d.c \
    ../core/wheels.c ../core/intro.c ../core/font.c ../core/hle_bios.c ../core/vxm_vecx.c \
    ../core/e6809.c ../core/dlopt.c ../core/font5x7.c -lm
# run it in a folder that has vectrex/hyperchase.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: DETAIL, MARGIN=t, SNAPT=t1,t2 ... see the source)
```

`sim.c` (pictures per color sector) and `trace.c` (which cartridge instruction
drew each vector) are older bench programs; their usage is in their headers.
