// Included from AfterRain.cpp. Keyboard and touch paths share progression and sound.
namespace
{
constexpr auto SeoulSlot = TEXT("SeoulPlay-v1");
FLinearColor SeoulColor(uint32 Packed)
{
    return FLinearColor::FromSRGBColor(
        FColor(uint8(Packed >> 24), uint8(Packed >> 16), uint8(Packed >> 8), uint8(Packed)));
}
} // namespace

void ARainPawn::LoadProfile()
{
    auto* Save = Cast<USeoulProfile>(UGameplayStatics::LoadGameFromSlot(SeoulSlot, 0));
    if (!Save)
        return;
    auto& Job = Stream->CourierJob;
    auto& Collection = Stream->Garage;
    Job.book.restore(Save->EvidenceCount, Save->Decisions, Save->PressMask);
    Job.balance = std::clamp<int64>(Save->Earnings, 0, 1000000000000LL);
    Job.stamps = uint64(Save->Stamps) & ((uint64(1) << Metro::SiteCount) - 1);
    Weather = FMath::Clamp(Save->Weather, 0, 3);
    Site = FMath::Clamp(Save->Region, 0, Metro::SiteCount - 1);
    Stream->Pad.muted = Save->Muted;
    Collection.owned = (Save->Owned & 63) | 1;
    Collection.selected = Collection.has(Save->Paint) ? Save->Paint : 0;
    Collection.medals = Save->Medals & 1023;
    for (int32 I = 0; I < Metro::TotalEvents && I < Save->Records.Num(); ++I)
    {
        double Best = Save->Records[I];
        if (Best > 0 && Best < 86400)
            Stream->Race.best[I] = Best;
    }
}
void ARainPawn::Persist()
{
    if (!Stream || !Failure.IsEmpty())
        return;
    auto* Save = Cast<USeoulProfile>(UGameplayStatics::CreateSaveGameObject(USeoulProfile::StaticClass()));
    if (!Save)
        return;
    Save->EvidenceCount = Stream->CourierJob.book.done;
    Save->Decisions = Stream->CourierJob.book.choices;
    Save->PressMask = Stream->CourierJob.book.press;
    Save->Earnings = Stream->CourierJob.balance;
    Save->Stamps = int64(Stream->CourierJob.stamps);
    Save->Weather = Weather;
    Save->Region = Site;
    Save->Owned = Stream->Garage.owned;
    Save->Paint = Stream->Garage.selected;
    Save->Medals = Stream->Garage.medals;
    Save->Muted = Stream->Pad.muted;
    for (double Record : Stream->Race.best)
        Save->Records.Add(Record);
    if (!UGameplayStatics::SaveGameToSlot(Save, SeoulSlot, 0))
        UE_LOG(LogTemp, Warning, TEXT("SeoulPlay profile write failed"));
}
void ARainPawn::SuspendGame()
{
    if (Stream && TouchLayout)
    {
        Stream->Pad.open(Phone::Page::Menu);
        if (Wave)
            Wave->ResetAudio();
    }
    Persist();
}
void ARainPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
    Persist();
    if (Mixer)
        Mixer->Stop();
    Super::EndPlay(Reason);
}
void ARainPawn::StartAudio()
{
    Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(48000);
    Wave->NumChannels = 2;
    Wave->Duration = INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping = false;
    Mixer = NewObject<UAudioComponent>(this);
    Mixer->bAutoActivate = false;
    Mixer->bAllowSpatialization = false;
    Mixer->SetSound(Wave);
    Mixer->RegisterComponent();
    MixEngine(false, false);
    Mixer->Play();
}
void ARainPawn::MixEngine(bool Braking, bool Hit)
{
    if (!Wave || !Stream)
        return;
    constexpr int32 MaxFrames = 4800;
    const int32 Frames = MaxFrames - Wave->GetAvailableAudioByteCount() / 4;
    if (Frames <= 0)
        return;
    const auto& Pad = Stream->Pad;
    const bool Quiet = Flying || MapOpen || CaseOpen || Pad.muted || Pad.page != Phone::Page::Road;
    TArray<float> Samples;
    TArray<int16> PCM;
    Samples.SetNumUninitialized(Frames * 2);
    PCM.SetNumUninitialized(Frames * 2);
    Stream->Motor.render(Sim, Stream->Race, Weather == 2, Braking, Hit, Quiet, Samples.GetData(), Frames);
    for (int32 I = 0; I < PCM.Num(); ++I)
        PCM[I] = int16(Samples[I] * 32767.f);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num() * 2);
}
void ARainPawn::Repaint()
{
    if (Finish && Stream)
        Finish->SetVectorParameterValue(TEXT("BodyColor"),
                                        SeoulColor(Phone::Garage::colors[Stream->Garage.selected]));
}
void ARainPawn::BeginSprint(int32 Id)
{
    Travel(Metro::course(Id).site, Id == Metro::Neon::id);
    if (Id == Metro::Neon::id)
        Weather = 3;
    if (!Failure.IsEmpty() || !Stream->Race.begin(Id, Stream->World, Sim) ||
        !Stream->Rival.begin(Id, Stream->World))
        Failure = TEXT("Course start unavailable");
    Stream->LastAward = 0;
    Look = Sim.yaw;
}
void ARainPawn::ToggleJob()
{
    auto& Job = Stream->CourierJob;
    if (Job.active)
    {
        Job.cancel();
        return;
    }
    Travel(Site);
    if (!Failure.IsEmpty() || !Job.begin(Site, Sim))
        Failure = TEXT("Dispatch start unavailable");
    Look = Sim.yaw;
}
void ARainPawn::ToggleFlight()
{
    if (Stream->Race.active || Stream->CourierJob.active)
        return;
    Flying = !Flying;
    if (Flying)
    {
        Drone = Sim.player();
        Altitude = Sim.ground(Drone) + 160;
        Pitch = .52;
    }
    else
    {
        Pitch = .15;
        Look = Sim.driving ? Sim.yaw : Sim.heading;
    }
}
void ARainPawn::Use()
{
    if (Flying || (Stream && Stream->Race.active))
        return;
    if (Stream && Stream->CourierJob.handOff(Sim))
    {
        CaseOpen = Stream->CourierJob.story;
        Persist();
        return;
    }
    if (!Sim.interact() && Stream)
        Stream->Pad.flash(Sim.driving ? (std::abs(Sim.velocity) > 2 ? 1 : 4) : 3);
}
bool ARainPawn::TouchControls(APlayerController* PC, float Delta, AfterRain::Controls& Out, double& Climb)
{
    using Phone::Act;
    using Phone::Page;
    auto& Pad = Stream->Pad;
    int32 W, H;
    PC->GetViewportSize(W, H);
    if (W < 1 || H < 1)
        return false;
    Pad.resize(W, H);
    Phone::Fingers Samples{};
    for (int32 I = 0; I < int32(Samples.size()); I++)
    {
        float X = 0, Y = 0;
        bool Down = false;
        PC->GetInputTouchState(static_cast<ETouchIndex::Type>(I), X, Y, Down);
        Samples[I] = {{X, Y}, Down};
    }
    const auto Frame = Pad.step(Samples, Sim.driving && !Flying, std::abs(Sim.velocity), Delta);
    const auto Key = Frame.tap;
    auto& Garage = Stream->Garage;
    switch (Key.action)
    {
    case Act::Pause:
        Pad.open(Page::Menu);
        break;
    case Act::Resume:
        Pad.open(Page::Road);
        break;
    case Act::Sky:
        Weather = (Weather + 1) % 4;
        Persist();
        break;
    case Act::Sound:
        Pad.muted = !Pad.muted;
        Persist();
        break;
    case Act::View:
        View = (View + 1) % 3;
        Pad.open(Page::Road);
        break;
    case Act::Interact:
        Use();
        Pad.open(Page::Road);
        break;
    case Act::Delivery:
        ToggleJob();
        Pad.open(Page::Road);
        break;
    case Act::ReturnCar:
        Travel(Site);
        Pad.open(Page::Road);
        break;
    case Act::Flight:
        ToggleFlight();
        Pad.open(Page::Road);
        break;
    case Act::Cup:
        Pad.open(Page::Cup);
        break;
    case Act::Race:
        BeginSprint(Key.value);
        Pad.open(Page::Road);
        break;
    case Act::Garage:
        Pad.paint = Garage.selected;
        Pad.open(Page::Garage);
        break;
    case Act::Paint:
        Pad.paint = Key.value;
        Pad.notice = 0;
        break;
    case Act::Buy:
        if (Garage.equip(Pad.paint, Stream->CourierJob))
        {
            Repaint();
            Persist();
            Pad.open(Page::Road);
        }
        else
            Pad.flash(2);
        break;
    case Act::Map:
        Pad.district = Site;
        Pad.tab = Site / 9;
        Pad.open(Page::Map);
        break;
    case Act::Previous:
        Pad.tab = (Pad.tab + 3) % 4;
        Pad.district = Pad.tab * 9;
        break;
    case Act::Next:
        Pad.tab = (Pad.tab + 1) % 4;
        Pad.district = Pad.tab * 9;
        break;
    case Act::District:
        Pad.district = Key.value;
        break;
    case Act::Travel:
        Travel(Pad.district);
        Pad.open(Page::Road);
        Persist();
        break;
    default:
        break;
    }
    if (Pad.page != Page::Road || !Failure.IsEmpty())
    {
        MixEngine(false, false);
        return false;
    }
    if (Key.action == Act::Idle)
    {
        Out = Frame.input;
        Climb = Frame.altitude;
        if (Frame.drag.length() > .01)
        {
            Look += Frame.drag.x * .008;
            Pitch = FMath::Clamp(Pitch + Frame.drag.y * .006, -.32, Flying ? 1.43 : .85);
            Hold = 1.65;
        }
    }
    return true;
}
