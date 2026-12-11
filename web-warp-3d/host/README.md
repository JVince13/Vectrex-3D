# host/ — simulators for a PC / simulateurs pour PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Web Warp image and Vectrex system ROM (not provided).
Servent à mesurer l'image et le calage de la roue sans console ; il faut **votre
propre** image de la cartouche et la ROM système (non fournies).

```
CORE="../core/ww3d.c ../core/intro.c ../core/font.c ../core/hle_bios.c ../core/font5x7.c ../core/vxm_vecx.c ../core/e6809.c"
# the PiTrex driver against a model of the wheel    / le pilote PiTrex face à un modèle de la roue
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c $CORE -lm
# run it in a folder that has vectrex/webwarp.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: START4, BTN=t0-t1:mask;..., JOY=t0-t1:x:y;..., NOWHEEL, BADDBG, CUTDBG ... see the source)

# pictures of both eyes at given times / images des deux yeux à des instants donnés
gcc -O2 -I../core -o sim sim.c $CORE -lm
#   sim webwarp.bin bios.bin SECONDS outdir t1,t2,... script   (env: NOINTRO, COLOURS, CONV, TXTDUMP, LINEDUMP ...)
```

`pitrexstub/` replaces Malban's library for the simulation.
