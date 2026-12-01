# host/ — simulators for a PC / simulateurs pour PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Fortress of Narzod image and Vectrex system ROM (not provided).
Servent à mesurer l'image et le calage de la roue sans console ; il faut **votre
propre** image de la cartouche et la ROM système (non fournies).

```
# picture per color sector (snapshots)           / image par secteur de couleur
gcc -O2 -w -DNZ_HOST -I../core -o sim sim.c dump.c ../core/nz3d.c ../core/vxm.c \
    ../core/e6809.c ../core/font.c ../core/intro.c -lm
./sim narzod.bin bios.bin 30 outdir

# the PiTrex driver against a model of the wheel    / le pilote PiTrex face à un modèle de la roue
gcc -O2 -w -DPITREX_SIM -I../core -Iww/pitrexstub -o wwsim ww/wwsim.c ../core/nz3d.c \
    ../core/vxm.c ../core/e6809.c ../core/font.c ../core/intro.c -lm
# run it in a folder that has vectrex/narzod.bin and vectrex/bios.bin
```

```
# the fast emulation path is bit-identical to the slow one / émulation rapide = lente
gcc -O2 -w -DNZ_HOST -I../core -o vxmcheck vxmcheck.c ../core/nz3d.c ../core/vxm.c \
    ../core/e6809.c ../core/font.c ../core/intro.c -lm
```
