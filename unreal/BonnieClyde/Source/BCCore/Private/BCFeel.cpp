#include "BCFeel.h"

namespace BCFeel
{
	TAutoConsoleVariable<float> Mouse(TEXT("bc.Feel.Mouse"), 1.f, TEXT("Speed of the view with the mouse."));
	TAutoConsoleVariable<float> Stick(TEXT("bc.Feel.Stick"), 1.f, TEXT("Speed of the view with the right stick."));
	TAutoConsoleVariable<float> AimAssist(TEXT("bc.Feel.AimAssist"), 1.f, TEXT("Slowing down and leaning towards a target with a gamepad. 0: none."));
	TAutoConsoleVariable<float> AimTime(TEXT("bc.Feel.AimTime"), 1.f, TEXT("Time until the gun is at the eye. 0.5: twice as fast."));
	TAutoConsoleVariable<float> Recoil(TEXT("bc.Feel.Recoil"), 1.f, TEXT("Kick of all guns. 0: none."));
	TAutoConsoleVariable<float> Spread(TEXT("bc.Feel.Spread"), 1.f, TEXT("Width of the cone of all guns. For guests the server allows no less than 0.7."));
	TAutoConsoleVariable<float> Steer(TEXT("bc.Feel.Steer"), 1.f, TEXT("How fast the wheel turns with keys and stick."));
	TAutoConsoleVariable<float> Grip(TEXT("bc.Feel.Grip"), 1.f, TEXT("Grip of all tyres."));
	TAutoConsoleVariable<float> Brake(TEXT("bc.Feel.Brake"), 1.f, TEXT("Strength of all brakes."));
	TAutoConsoleVariable<float> CarHold(TEXT("bc.Feel.CarHold"), 1.f, TEXT("How firmly the tail of a car holds the road. 0: it comes round in a fast bend, 2: it never does."));
	TAutoConsoleVariable<float> CarCamera(TEXT("bc.Feel.CarCamera"), 1.f, TEXT("How quickly the camera swings round behind the car."));
}
