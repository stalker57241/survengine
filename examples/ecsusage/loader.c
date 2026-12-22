#include "surv/core.h"
#include "surv/common.h"
#include "freeecs/common.h"

extern Scene Game;

int preinit ( void ) {
	ecsInit ( );

	survLoadScene ( &Game );

	return OK;
}

void postterminate ( void ) {
	ecsShutdown ( );
}