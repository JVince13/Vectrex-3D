# host/ — PC simulators / Simulateurs sur PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Web Warp image and Vectrex system ROM (not provided).
Ces programmes permettent de contrôler l'image et la synchronisation de la roue sans
console. Ils nécessitent **votre propre** ROM du jeu et celle du Vectrex (non fournies).

```
CORE="../core/ww3d.c ../core/intro.c ../core/font.c ../core/hle_bios.c ../core/font5x7.c ../core/vxm_vecx.c ../core/e6809.c"
# the PiTrex driver against a model of the wheel    / le programme PiTrex avec une roue simulée
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c $CORE -lm
# run it in a folder that has vectrex/webwarp.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: START4, BTN=t0-t1:mask;..., JOY=t0-t1:x:y;..., NOWHEEL, BADDBG, CUTDBG ... see the source)

# pictures of both eyes at given times / image des deux yeux à des instants donnés
gcc -O2 -I../core -o sim sim.c $CORE -lm
#   sim webwarp.bin bios.bin SECONDS outdir t1,t2,... script   (env: NOINTRO, COLOURS, CONV, TXTDUMP, LINEDUMP ...)
```

`pitrexstub/` replaces Malban's library for the simulation.
