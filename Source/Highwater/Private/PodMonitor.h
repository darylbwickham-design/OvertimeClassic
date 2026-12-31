#pragma once
class AActor;

namespace HighwaterPodMonitor
{
    void Install();
    void Uninstall();
    void OnCinematicPost(AActor* Owner);
}
