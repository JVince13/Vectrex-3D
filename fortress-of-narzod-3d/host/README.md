# host/ — PC simulators / Simulateurs sur PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Fortress of Narzod image and Vectrex system ROM (not provided).
Ces programmes permettent de contrôler l'image et la synchronisation de la roue sans
console. Ils nécessitent **votre propre** ROM du jeu et celle du Vectrex (non fournies).

```
# picture per color sector (snapshots)           / image de chaque couleur
gcc -O2 -w -DNZ_HOST -I../core -o sim sim.c dump.c ../core/nz3d.c ../core/vxm.c \
    ../core/e6809.c ../core/font.c -lm
./sim narzod.bin bios.bin 30 outdir

# the PiTrex driver against a model of the wheel    / le programme PiTrex avec une roue simulée
gcc -O2 -w -DPITREX_SIM -I../core -Iww/pitrexstub -o wwsim ww/wwsim.c ../core/nz3d.c \
    ../core/vxm.c ../core/e6809.c ../core/font.c -lm
# run it in a folder that has vectrex/narzod.bin and vectrex/bios.bin
```

```
# the fast emulation path is bit-identical to the slow one / contrôle : l'émulation rapide donne le même résultat
gcc -O2 -w -DNZ_HOST -I../core -o vxmcheck vxmcheck.c ../core/nz3d.c ../core/vxm.c \
    ../core/e6809.c ../core/font.c -lm
```
