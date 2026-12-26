# host/ — PC simulators / Simulateurs sur PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Star Hawk image and Vectrex system ROM (not provided).
Ces programmes permettent de contrôler l'image et la synchronisation de la roue sans
console. Ils nécessitent **votre propre** ROM du jeu et celle du Vectrex (non fournies).

```
# the PiTrex driver against a model of the wheel    / le programme PiTrex avec une roue simulée
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c ../core/*.c -lm
# run it in a folder that has vectrex/starhawk.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: PLAY=script, PITREX_ACC, PI_SLOWER, CUTDBG, SNAPT=t1,t2 ... see the source)

# pictures of both eyes at given times / image des deux yeux à des instants donnés
gcc -O2 -I../core -o sim sim.c ../core/*.c -lm
```

`pitrexstub/` replaces Malban's library for the simulation. `../tools/trace_sh.c`
links every vector to the cartridge instruction that drew it; its usage is in
its header.
