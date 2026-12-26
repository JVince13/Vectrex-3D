# host/ — PC simulators / Simulateurs sur PC

They need **your own** Stevedore image and Vectrex system ROM (not provided).
Ils nécessitent **votre propre** ROM de Stevedore et celle du Vectrex (non fournies).

```
# the PiTrex driver against a model of the wheel / le programme PiTrex avec une roue simulée
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c ../core/ww3d.c \
    ../core/wheels.c ../core/font.c ../core/vxm_vecx.c ../core/e6809.c -lm
# run it in a folder that has vectrex/stevedore.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: DETAIL, MARGIN=t, SNAPT=t1,t2, JOY=..., START4=t ... see the source)

# pictures per colour sector / image de chaque couleur
gcc -O2 -I../core -o sim sim.c ../core/ww3d.c ../core/wheels.c ../core/font.c \
    ../core/vxm_vecx.c ../core/e6809.c -lm
# dumpk.c / dumpt.c: the classified vectors and the per-sector lists of one picture
```
