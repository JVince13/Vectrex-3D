# host/ — simulators for a PC / simulateurs pour PC

They need **your own** Stevedore image and Vectrex system ROM (not provided).
Il faut **votre propre** image de Stevedore et la ROM système (non fournies).

```
# the PiTrex driver against a model of the wheel / le pilote PiTrex face à un modèle de la roue
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c ../core/ww3d.c \
    ../core/wheels.c ../core/font.c ../core/vxm_vecx.c ../core/e6809.c -lm
# run it in a folder that has vectrex/stevedore.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: DETAIL, MARGIN=t, SNAPT=t1,t2, JOY=..., START4=t ... see the source)

# pictures per colour sector / images par secteur de couleur
gcc -O2 -I../core -o sim sim.c ../core/ww3d.c ../core/wheels.c ../core/font.c \
    ../core/vxm_vecx.c ../core/e6809.c -lm
# dumpk.c / dumpt.c: the classified vectors and the per-sector lists of one picture
```
