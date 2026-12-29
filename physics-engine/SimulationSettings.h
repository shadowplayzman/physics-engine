#ifndef SIMULATION_SETTINGS_H
#define SIMULATION_SETTINGS_H

struct LightingSettings {
	bool bloomEnabled = true;
	float bloomThreshold = 1.05f;
	float bloomIntensity = 0.85f;
	float exposure = 1.15f;

	float ambientStrength = 0.08f;

	bool aoEnabled = true;
	float aoStrength = 0.45f;

	float atmosphereStrength = 1.0f;
};

struct SimulationSettings {
	double TimeScale = 2000000.0;
	double SimulationTime = 0.0;

	bool paused = false;
	bool ResetRequested = false;

	LightingSettings lighting;
};


#endif // !SIMULATION_SETTINGS_H

