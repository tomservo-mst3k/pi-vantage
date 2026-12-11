High scores, one file per game (<game>.hi, the same format as MAME).
The emulator loads a game's file once the game has set up its table, and
saves it whenever the table changes and when the game ends, so scores
survive a reboot or power cut. Delete a file (or use "Reset high scores" in
the game's options) to go back to the game's own table.
Where each game keeps its table comes from hiscore.dat (from MAME).
