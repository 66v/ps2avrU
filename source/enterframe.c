
#include "quickmacro.h"
#include "quickswap.h"
#include "custommacro.h"
#include "ledrender.h"
#include "fncontrol.h"
#include "dualaction.h"
#include "enterframe.h"

// PS/2 에서는 갱신하지 않으므로 프레임당 1틱으로 남는다.
static uint8_t _frameTicks = 1;

uint8_t getFrameTicks(void){
	return _frameTicks;
}

void setFrameTicks(uint8_t xTicks){
	_frameTicks = xTicks;
}

void enterFrame(void){

	enterFrameForMapper();
	enterFrameForQuickSwap();
	enterFrameForCustomMacro();
	enterFrameForFnControl();
	enterFrameForDualAction();

	renderLED();
	
}
