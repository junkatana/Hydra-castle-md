// Hydra Castle Labyrinth - Mega Drive. GPLv2.
#include <genesis.h>
#include "video.h"
void hydra_game(void);
int main(bool hard)
{
	(void)hard;
	som_init();
	vid_init();
	hydra_game();
	return 0;
}
