#include"SandBoxUI.h"
#include"CelestialBody.h"
#include"Constants.h"
#include"SimulationSettings.h"
#include"mesh.h"
#include"SimulationState.h"
#include"IMGUI/imgui.h"
#include"PlanetSpawer.h"
#include<algorithm>
bool preserveDensity=true;
PlanetSpawner spawner;

static void DrawSimulationTime(double seconds) {
    const int SecondsPerMinute = 60;
    const int SecondsPerHour = 60 * SecondsPerMinute;
    const int SecondsPerDay = 24 * SecondsPerHour;
    const int SecondsPerYear = static_cast<int>(365.25 * SecondsPerDay);

    int years = static_cast<int>(seconds / SecondsPerYear);
    seconds -= years * SecondsPerYear;

    int days = static_cast<int>(seconds / SecondsPerDay);
    seconds -= days * SecondsPerDay;

    int hours = static_cast<int>(seconds / SecondsPerHour);
    seconds -= hours * SecondsPerHour;

    int minutes = static_cast<int>(seconds / SecondsPerMinute);

    ImGui::Text("Simulation Time");

    ImGui::Text("%d Years", years);
    ImGui::Text("%d Days", days);
    ImGui::Text("%d Hours", hours);
    ImGui::Text("%d Minutes", minutes);
}


void SandBoxUI::DrawSimulationWindow(SimulationSettings& settings, SimulationState& simulationState, Universe& universe, Camera& camera) {
    CelestialBody* body = camera.GetTargetBody();
    ImGui::Begin("Physics Engine");

    ImGui::Separator();

    ImGui::Text("Simulation!");

    double min = 0.0;
    double max = 5000000.0;

    ImGui::SliderScalar("Time Scale",ImGuiDataType_Double, &settings.TimeScale, &min, &max);

    ImGui::Checkbox("Pause Simulation", &settings.paused);
    if (simulationState !=SimulationState::CameraTranstion) {
         if (ImGui::Button("Reset Solar System")) {
             settings.ResetRequested = true;
         }

    }

    ImGui::Separator();

    ImGui::Text("Status");

    const char* stateString = "";

    switch (simulationState) {
        case SimulationState::Running:
            stateString = "Running";
            break;
        case SimulationState::CameraTranstion:
            stateString = "Camera Transition";
            break;
        case SimulationState::Paused:
            stateString = "Paused";
            break;
    }

    ImGui::Text("State: %s", stateString);

    ImGui::Text("Bodies: %zu", universe.BodyCount());

    if (body != nullptr) {
        ImGui::Text("Target: %s", body->Name.c_str());
    }

    ImGui::Separator();
    ImGui::Text("FPS %.1f", ImGui::GetIO().Framerate);
    DrawSimulationTime(settings.SimulationTime);

    ImGui::Separator();
    if (ImGui::CollapsingHeader("Lighting")) {
        LightingSettings& l = settings.lighting;
        ImGui::Checkbox("Bloom (Sun Glow)", &l.bloomEnabled);
        ImGui::SliderFloat("Bloom Threshold", &l.bloomThreshold, 0.5f, 3.0f, "%.2f");
        ImGui::SliderFloat("Bloom Intensity", &l.bloomIntensity, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat("Exposure", &l.exposure, 0.3f, 2.5f, "%.2f");
        ImGui::Separator();
        ImGui::Checkbox("Ambient Occlusion", &l.aoEnabled);
        ImGui::SliderFloat("AO Strength", &l.aoStrength, 0.0f, 1.5f, "%.2f");
        ImGui::SliderFloat("Ambient Fill", &l.ambientStrength, 0.0f, 0.4f, "%.2f");
        ImGui::SliderFloat("Atmosphere Glow", &l.atmosphereStrength, 0.0f, 2.0f, "%.2f");
    }

    ImGui::End();


}
void SandBoxUI::DrawPlanetWindow(SimulationSettings& settings, SimulationState& simulationState, Universe& universe, Camera& camera) {
    CelestialBody* body = camera.GetTargetBody();
    double min = 1.0;
    double max = 500.0;

    ImGui::Begin("Planet Inspector");

    // Check for nullptr BEFORE reading body->radius or body->mass to prevent crashes.
    if (body != nullptr) {
        double radiusPercentage = (body->originalRadius > 0.0)
            ? (body->radius / body->originalRadius) * 100.0
            : 100.0;
        double massPercentage = (body->originalMass > 0.0)
            ? (body->mass / body->originalMass) * 100.0
            : 100.0;

        ImGui::Text("Name: %s", body->Name.c_str());
        ImGui::Separator();
        ImGui::Checkbox("Preserve Density", &preserveDensity);
        ImGui::SameLine();
        ImGui::TextDisabled("(?)");
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("When enabled, changing the radius automatically\n"
                "updates the mass to keep density constant.");
        }

        // Only update body values when the user actually moves a slider (avoids rounding drift each frame).
        if (ImGui::SliderScalar("Radius", ImGuiDataType_Double, &radiusPercentage, &min, &max, "%.0f%%")) {
            body->SetRadiusPercentage(radiusPercentage, preserveDensity);
        }
        ImGui::Text("Actual Radius: %.2e m", body->radius);
        if (preserveDensity) {
            ImGui::Text("Actual Mass: %.3e kg ", body->mass);
        }
        else
        {
            if (ImGui::SliderScalar("Mass", ImGuiDataType_Double, &massPercentage, &min, &max,"%.0f%%")) {
                body->SetMassPercentage(massPercentage);
            }
            ImGui::Text("Actual Mass: %.3e kg ", body->mass);
        }
        ImGui::Separator();
        ImGui::Text("Rendering");
        if (body->Name == "Sun") {
            ImGui::Text("Distance from Sun: 0.00 AU");

        }
        else {
            double distance = glm::length(body->transform.position);
            double distanceInAU = distance / Constants::Astronomy::AU;
            ImGui::Text("Distance from Sun: %.3f AU", distanceInAU);
        }


        ImGui::Separator();
        ImGui::Text("Velocity");
        ImGui::Text("X: %.2f m/s", body->velocity.x);
        ImGui::Text("Y: %.2f m/s", body->velocity.y);
        ImGui::Text("Z: %.2f m/s", body->velocity.z);
        
        glm::dvec3 velocity = body->velocity;
        bool velocityChanged = false;
        velocityChanged |= ImGui::InputDouble("Velocity X", &velocity.x);
        velocityChanged |= ImGui::InputDouble("Velocity Y", &velocity.y);
        velocityChanged |= ImGui::InputDouble("Velocity Z", &velocity.z);
        if (velocityChanged) {
            body->SetVelocity(velocity);
        }

        ImGui::Separator();
        ImGui::Text("Position");
        ImGui::Text("X: %.2e m", body->transform.position.x);
        ImGui::Text("Y: %.2e m", body->transform.position.y);
        ImGui::Text("Z: %.2e m", body->transform.position.z);
        ImGui::Separator();
        ImGui::Text("Trails");
        ImGui::InputInt("Trail Length", &body->trailSettings.displayedPoints);
        body->trailSettings.displayedPoints = std::clamp(body->trailSettings.displayedPoints, 1, 5000);
        ImGui::Text("Trail Points: %zu", body->trail.size());
        ImGui::Separator();
        ImGui::ColorEdit3("Trail Color", &body->trailSettings.color.x);
    }
    else {
        ImGui::Text("No Planet Selected");
    }

    ImGui::End();

}
void SandBoxUI::DrawPlanetSpawner(SimulationSettings& settings,SimulationState& state,Universe& universe,Camera& camera,Mesh& sphereMesh) {
    ImGui::Begin("Planet Spawner");
    const char* templates[] = {
        "Custom",
        "Mercury",
        "Venus",
        "Earth",
        "Mars",
        "Jupiter",
        "Saturn",
        "Uranus",
        "Neptune",
        "Sun"
    };

    int currentTemplate = static_cast<int>(spawner.SelectedTemplate);

    char nameBuffer[64];
    strcpy_s(nameBuffer, spawner.name.c_str());
    if (ImGui::Combo("Template", &currentTemplate, templates, IM_ARRAYSIZE(templates))) {
        spawner.SelectedTemplate = static_cast<PlanetSpawner::Template>(currentTemplate);
        spawner.loadTemplate();
    }

    if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
        spawner.name = nameBuffer;


    }
        ImGui::InputDouble("Radius(m)", &spawner.radius,0.0,0.0,"%.3e");
        ImGui::InputDouble("Mass (Kg)", &spawner.mass, 0.0, 0.0, "%.3e");
        ImGui::Separator();
        ImGui::Text("Position");
        ImGui::InputDouble("Position X", &spawner.position.x);
        ImGui::InputDouble("Position Y", &spawner.position.y);
        ImGui::InputDouble("Position Z", &spawner.position.z);
        ImGui::Separator();
        ImGui::Text("Velocity");
        ImGui::InputDouble("Velocity X", &spawner.velocity.x);
        ImGui::InputDouble("Velocity Y", &spawner.velocity.y);
        ImGui::InputDouble("Velocity Z", &spawner.velocity.z);

        ImGui::Separator();
        ImGui::Text("Appearance");

        ImGui::ColorEdit3("Planet Color", &spawner.planetColor.x);
        ImGui::ColorEdit3("Trail Color", &spawner.trailColor.x);

        if (ImGui::Button("Spawn Planet")) {
            spawner.Spawn(universe, sphereMesh);
        }


    ImGui::End();
}