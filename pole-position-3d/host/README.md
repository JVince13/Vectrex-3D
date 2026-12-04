# host/ — simulators for a PC / simulateurs pour PC

Used to measure the picture and the wheel timing without a console. They need
**your own** Pole Position image and Vectrex system ROM (not provided).
Servent à mesurer l'image et le calage de la roue sans console ; il faut **votre
propre** image de la cartouche et la ROM système (non fournies).

```
# the PiTrex driver against a model of the wheel    / le pilote PiTrex face à un modèle de la roue
gcc -O2 -DPITREX_SIM -Ipitrexstub -I../core -o pitrex_sim pitrex_sim.c ../core/*.c -lm
# run it in a folder that has vectrex/pole.bin and vectrex/bios.bin:
#   pitrex_sim SECONDS   (env: PLAY=script, PITREX_ACC, PI_SLOWER, CUTDBG, SNAPT=t1,t2 ... see the source)

# pictures of both eyes at given times / images des deux yeux à des instants donnés
gcc -O2 -I../core -o sim sim.c ../core/*.c -lm
```

`pitrexstub/` replaces Malban's library for the simulation. `../tools/trace_pp.c`
links every vector to the cartridge instruction that drew it; its usage is in
its header.
