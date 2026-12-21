/* fourway.h - games built for a 4-way joystick (from MAME's input
   definitions, and since r31 controls.dat).  Used by key.c for 4-way joystick emulation, and by the
   game menu to show each game's default. */
#ifndef VT_FOURWAY_H
#define VT_FOURWAY_H
static const char *fourway_games[] = {
   "pacman", "puckman", "mspacman", "mspacatk", "pacplus", "pacheart", "hangly", "piranha", "pacmanbl",
   "crush2", "eyes", "mrtnt", "theglob", "jrpacman", "eggor", "nmouse", "vanvan", "dkong", "dkongjp",
   "dkongjr", "dkjrjp", "mrdo", "ladybug", "pengo2u", "amidar", "amidaru", "turtles", "600", "frogger",
   "anteater", "checkman", "zigzag", "jumpshot",
   /* r31: 4-way per controls.dat (control panels and manuals) */
   "armorcar", "devilfsh", "docastle", "tazmania", "yankeedo", NULL };
#endif
