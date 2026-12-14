#include "client.h"
#include "render.h"
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#define PMF_JUMPING 0x2000
#define JUMP_LAND_SLOWDOWN_TIME 1800

DWORD cgame_mp;
#define M_DrawShadowString(x,y,font,fontscale,color,text,a,b,c) \
	RE_SetColor(vColorBlack); \
	SCR_DrawString(x + 1,y + 1,font,fontscale,vColorBlack,text,a,b,c); \
	RE_SetColor(color); \
	SCR_DrawString(x,y,font,fontscale,color,text,a,b,c); \
	RE_SetColor(NULL);

static playerState_t* PM_PlayerState()
{
	return (*(pmove_t**)(cgame_mp + 0x1a0ed0))->ps; // pm
}

// the server turns the slowdown off with jump_slowdownEnable 0 (on if it doesn't set it)
static bool Jump_SlowdownDisabled()
{
	char* jump_slowdownEnable = Info_ValueForKey(cs1, "jump_slowdownEnable");
	return *jump_slowdownEnable && atoi(jump_slowdownEnable) == 0;
}

static double Jump_SlowdownFactor()
{
	if (Jump_SlowdownDisabled())
		return 1.0;

	playerState_t* ps = PM_PlayerState();
	if (ps->pm_time < 1700)
		return (double)ps->pm_time * 0.00088235294 + 1.0;
	return 2.5;
}

void Jump_ApplySlowdown()
{
	playerState_t* ps = PM_PlayerState();

	if (ps->pm_flags & PMF_JUMPING)
	{
		float scale = 1.0;

		if (ps->pm_time <= JUMP_LAND_SLOWDOWN_TIME)
		{
			if (!ps->pm_time)
			{
				if ((float)(ps->jumpOriginZ + 18.0) <= ps->origin[2])
				{
					ps->pm_time = 1200;
					scale = 0.5;
				}
				else
				{
					ps->pm_time = JUMP_LAND_SLOWDOWN_TIME;
					scale = 0.64999998;
				}
			}
		}
		else
		{
			// Clear jump state
			ps->pm_flags &= ~PMF_JUMPING;
			ps->jumpOriginZ = 0.0;
			scale = 0.64999998;
		}

		if (Jump_SlowdownDisabled())
			return;
		VectorScale(ps->velocity, scale, ps->velocity);
	}
}
uintptr_t resume_addr_PM_WalkMove;
__declspec(naked) void hook_PM_WalkMove_Naked()
{
	__asm
	{
		pushad;
		call Jump_ApplySlowdown;
		popad;
		jmp resume_addr_PM_WalkMove;
	}
}

void hook_PM_SlideMove(float primal_velocity_0, float primal_velocity_1, float primal_velocity_2)
{
	if (Jump_SlowdownDisabled())
		return;

	playerState_t* ps = PM_PlayerState();
	if (ps->pm_time)
	{
		ps->velocity[0] = primal_velocity_0;
		ps->velocity[1] = primal_velocity_1;
		ps->velocity[2] = primal_velocity_2;
	}
}
uintptr_t resume_addr_PM_SlideMove;
__declspec(naked) void hook_PM_SlideMove_Naked()
{
	__asm
	{
		mov eax, dword ptr[esp + 0x110 - 0xA8]
		mov ecx, dword ptr[esp + 0x110 - 0xAC]
		mov edx, dword ptr[esp + 0x110 - 0xB0]

		push eax
		push ecx
		push edx

		call hook_PM_SlideMove
		add esp, 12

		jmp resume_addr_PM_SlideMove
	}
}

void Jump_GetLandFactor()
{
	double factor = Jump_SlowdownFactor();

	__asm fld factor
}
uintptr_t resume_addr_Jump_Start;
__declspec(naked) void hook_Jump_Start_Naked()
{
	__asm
	{
		pushad;
		call Jump_GetLandFactor;
		popad;
		jmp resume_addr_Jump_Start;
	}
}

void custom_PM_GetReducedFriction()
{
	double friction = Jump_SlowdownFactor();

	__asm fld friction
}
__declspec(naked) void custom_PM_GetReducedFriction_Naked()
{
	__asm
	{
		pushad
		call custom_PM_GetReducedFriction
		popad
		ret
	}
}

// Hor+ widescreen FOV: cg_fov is treated as the 4:3 horizontal FOV, so wider screens gain
// view on the sides instead of losing it at the top and bottom (stock behaviour).
static float fovScale = 1.0f; // widened fov_x / stock fov_x for the current frame

float CG_GetFov_HorPlus() {
	float(*CG_GetFov)() = (float(*)())CGAME_OFF(ADDR(0x300344C0, 0, 0x3003FFC0)); // cg_fov clamped + zoom, returned in st0
	float fov = CG_GetFov();
	fovScale = 1.0f;

	int width = *(int*)CGAME_OFF(ADDR(0x3020D338, 0, 0x30487A80)), height = *(int*)CGAME_OFF(ADDR(0x3020D33C, 0, 0x30487A84)); // cg.refdef
	float aspect = height > 0 ? (float)width / height : 0;
	if (aspect > 4.0f / 3.0f && Cvar_VariableIntegerValue("cg_widescreenfov")) {
		float widened = HorPlusFov(fov, aspect);
		fovScale = widened / fov;
		fov = widened;
	}
	return fov;
}

int CG_CalcFov_HorPlus() {
	int(*CG_CalcFov)() = (int(*)())CGAME_OFF(ADDR(0x300345E0, 0, 0x300402B0));
	int inWater = CG_CalcFov();
	*(float*)CGAME_OFF(ADDR(0x3020F3A8, 0, 0x30489AF0)) /= fovScale; // zoomSensitivity = fov_x / cg_fov: keep mouse speed unchanged
	return inWater;
}

void CG_DrawFPS(float y) {
	cvar_t* xui_fps = Cvar_Get("cg_xui_fps", "1", CVAR_ARCHIVE);

	if (xui_fps->integer) {
		cvar_t* x = Cvar_Get("cg_xui_fps_x", "597", CVAR_ARCHIVE); // uh this x y values just look good with my hp bar
		cvar_t* y = Cvar_Get("cg_xui_fps_y", "8", CVAR_ARCHIVE);

		#define	FPS_FRAMES 4
		static int previousTimes[FPS_FRAMES];
		static int index;
		int	i, total;
		int	fps;
		static int previous;
		int	t, frameTime;

		t = timeGetTime();
		frameTime = t - previous;
		previous = t;
		previousTimes[index % FPS_FRAMES] = frameTime;
		index++;

		if (index > FPS_FRAMES) {
			total = 0;
			for (i = 0; i < FPS_FRAMES; i++) {
				total += previousTimes[i];
			}
			if (!total) {
				total = 1;
			}
			fps = 1000 * FPS_FRAMES / total;

			M_DrawShadowString(x->integer, y->integer, 1, .20, vColorWhite, va("FPS: %d", fps), NULL, NULL, NULL);
		}
	} else {
		void(*oCG_DrawFPS)(float) = (void(*)(float))CGAME_OFF(ADDR(0x30015AE0, 0, 0x30018090));
		oCG_DrawFPS(y);
	}
}
void CG_Init(DWORD base) {
	cgame_mp = base;
	
	__call(CGAME_OFF(ADDR(0x3001617E, 0, 0x3001875C)), (int)CG_DrawFPS);

	HUD_InitCgame(base); // widescreen HUD: projected points

	Cvar_Get("cg_widescreenfov", "1", CVAR_ARCHIVE);
	if (cod_uo) { // uo_cgame_mp_x86.dll 1.51; the movement hooks below are for 1.5 servers
		__call(CGAME_OFF(0x300402B1), (int)CG_GetFov_HorPlus);
		__call(CGAME_OFF(0x30041B10), (int)CG_CalcFov_HorPlus); // two callers in UO, one tail jump in 1.5
		__call(CGAME_OFF(0x30041DFA), (int)CG_CalcFov_HorPlus);
		*(UINT32*)CGAME_OFF(0x3008523C) = CVAR_ARCHIVE; // Enable cg_fov
		*(UINT32*)CGAME_OFF(0x3008570C) = CVAR_ARCHIVE; // Unlock cg_thirdpersonangle
		*(UINT32*)CGAME_OFF(0x3008571C) = CVAR_ARCHIVE; // Unlock cg_thirdperson
		return;
	}
	__call(CGAME_OFF(0x300345E1), (int)CG_GetFov_HorPlus);
	__jmp(CGAME_OFF(0x30034E31), (int)CG_CalcFov_HorPlus);
	
	*(UINT32*)CGAME_OFF(0x300769EC) = CVAR_ARCHIVE; // Enable cg_fov
	*(UINT32*)CGAME_OFF(0x30076E6C) = CVAR_ARCHIVE; // Unlock cg_thirdpersonangle
	*(UINT32*)CGAME_OFF(0x30076E7C) = CVAR_ARCHIVE; // Unlock cg_thirdperson

	__jmp(CGAME_OFF(0x30008822), (int)hook_PM_WalkMove_Naked);
	resume_addr_PM_WalkMove = CGAME_OFF(0x300088be);

	__jmp(CGAME_OFF(0x3000e171), (int)hook_PM_SlideMove_Naked);
	resume_addr_PM_SlideMove = CGAME_OFF(0x3000e18e);

	__jmp(CGAME_OFF(0x30008320), (int)hook_Jump_Start_Naked);
	resume_addr_Jump_Start = CGAME_OFF(0x3000833a);

	__jmp(CGAME_OFF(0x30007ae0), (int)custom_PM_GetReducedFriction_Naked);
}
