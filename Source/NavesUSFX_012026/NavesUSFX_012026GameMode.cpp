// Copyright Epic Games, Inc. All Rights Reserved.

#include "NavesUSFX_012026GameMode.h"
#include "NavesUSFX_012026Pawn.h"
#include "NaveFlota.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"

// ============================================================
//  Constructor
// ============================================================

ANavesUSFX_012026GameMode::ANavesUSFX_012026GameMode()
{
    DefaultPawnClass = ANavesUSFX_012026Pawn::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}

// ============================================================
//  BeginPlay
// ============================================================

void ANavesUSFX_012026GameMode::BeginPlay()
{
    Super::BeginPlay();

    SpawnearFlota();

    // Arrancar en estado autónomo
    EstadoFlota = EEstadoFlota::Autonomo;
    Temporizador = 0.f;
}

// ============================================================
//  Tick  –  máquina de estados de la flota
// ============================================================

void ANavesUSFX_012026GameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    Temporizador += DeltaSeconds;

    switch (EstadoFlota)
    {
        // ── AUTÓNOMO: esperar DuracionAutonomo segundos ────────────
    case EEstadoFlota::Autonomo:
        if (Temporizador >= DuracionAutonomo)
        {
            Temporizador = 0.f;
            OrdenarFormacionCono();
            EstadoFlota = EEstadoFlota::FormarCono;
        }
        break;

        // ── FORMANDO CONO: esperar a que todas lleguen (máx. 10s) ──
    case EEstadoFlota::FormarCono:
    {
        // Comprobar si todas las naves válidas ya están en formación
        bool bTodasEnFormacion = true;
        for (ANaveFlota* Nave : Flota)
        {
            if (Nave && Nave->Estado != EEstadoNave::EnFormacion)
            {
                bTodasEnFormacion = false;
                break;
            }
        }

        // Pasar a EnFormacion cuando lleguen todas o al cabo de 10s
        if (bTodasEnFormacion || Temporizador >= 10.f)
        {
            // Forzar estado en las naves que aún no llegaron
            for (ANaveFlota* Nave : Flota)
            {
                if (Nave) Nave->Estado = EEstadoNave::EnFormacion;
            }
            Temporizador = 0.f;
            EstadoFlota = EEstadoFlota::EnFormacion;
        }
        break;
    }

    // ── EN FORMACIÓN: esperar DuracionFormacion segundos ───────
    case EEstadoFlota::EnFormacion:
        if (Temporizador >= DuracionFormacion)
        {
            Temporizador = 0.f;
            VolverAAutonomo();
            EstadoFlota = EEstadoFlota::Autonomo;
        }
        break;
    }
}

// ============================================================
//  SpawnearFlota  –  crea las 20 naves con comportamientos
// ============================================================

void ANavesUSFX_012026GameMode::SpawnearFlota()
{
    UWorld* Mundo = GetWorld();
    if (!Mundo) return;

    Flota.Empty();

    // Los 5 comportamientos disponibles
    const TArray<EComportamiento> Comportamientos = {
        EComportamiento::Waypoints,
        EComportamiento::Circular,
        EComportamiento::Zigzag,
        EComportamiento::Espiral,
        EComportamiento::Pendulo
    };

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    for (int32 i = 0; i < NumNaves; ++i)
    {
        // Posición aleatoria en el escenario
        const FVector Pos(
            FMath::RandRange(-RangoSpawn, RangoSpawn),
            FMath::RandRange(-RangoSpawn, RangoSpawn),
            0.f);

        ANaveFlota* Nave = Mundo->SpawnActor<ANaveFlota>(
            ANaveFlota::StaticClass(), Pos, FRotator::ZeroRotator, Params);

        if (Nave)
        {
            // Asignar comportamiento cíclico (4 naves de cada tipo en 20)
            Nave->Comportamiento = Comportamientos[i % Comportamientos.Num()];
            Nave->Velocidad = FMath::RandRange(400.f, 750.f);
            Flota.Add(Nave);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("Flota: %d naves spawneadas."), Flota.Num());
}

// ============================================================
//  CalcularPosicionesCono
//  Genera posiciones en forma de cono frente al Pawn.
//  El vértice del cono apunta hacia el frente del Pawn.
//  Cada fila tiene más naves y más ancho que la anterior.
// ============================================================

TArray<FVector> ANavesUSFX_012026GameMode::CalcularPosicionesCono() const
{
    TArray<FVector> Posiciones;

    APlayerController* PC = GetWorld()
        ? GetWorld()->GetFirstPlayerController() : nullptr;
    APawn* Pawn = PC ? PC->GetPawn() : nullptr;
    if (!Pawn) return Posiciones;

    const FVector  PawnPos = Pawn->GetActorLocation();
    const FRotator PawnRot = Pawn->GetActorRotation();
    const FVector  Adelante = PawnRot.Vector();           // +X local → frente
    const FVector  Derecha = FRotationMatrix(PawnRot).GetScaledAxis(EAxis::Y);

    // El cono se construye hacia adelante del Pawn.
    // Fila 0 = punta (1 nave), filas siguientes = más anchas.
    //
    //   Pawn →  [F0]  [F1 F1]  [F2 F2 F2]  [F3 F3 F3 F3] …
    //
    // Número de naves por fila: fila i tiene (i+1) naves
    // Separación lateral en fila i: i * SeparacionLateral (factor de apertura)

    int32 NavesAsignadas = 0;
    int32 Fila = 0;

    while (NavesAsignadas < Flota.Num())
    {
        const int32 NavesEnFila = Fila + 1;   // fila 0→1 nave, fila 1→2 naves, etc.

        // Profundidad: alejarse del Pawn
        const float Profundidad = DistanciaCono + Fila * SeparacionProfundidad;
        const FVector CentroFila = PawnPos + Adelante * Profundidad;

        // Ancho: cada fila se abre un poco más
        const float AnchoFila = Fila * SeparacionLateral;

        for (int32 j = 0; j < NavesEnFila && NavesAsignadas < Flota.Num(); ++j)
        {
            // Distribuir naves centradas en la fila
            float Offset = 0.f;
            if (NavesEnFila > 1)
            {
                Offset = FMath::Lerp(-AnchoFila * 0.5f, AnchoFila * 0.5f,
                    (float)j / (float)(NavesEnFila - 1));
            }

            Posiciones.Add(CentroFila + Derecha * Offset);
            ++NavesAsignadas;
        }

        ++Fila;
    }

    return Posiciones;
}

// ============================================================
//  OrdenarFormacionCono
// ============================================================

void ANavesUSFX_012026GameMode::OrdenarFormacionCono()
{
    const TArray<FVector> Posiciones = CalcularPosicionesCono();

    for (int32 i = 0; i < Flota.Num(); ++i)
    {
        if (Flota[i] && Posiciones.IsValidIndex(i))
        {
            Flota[i]->IniciarFormacion(Posiciones[i]);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("Flota: formación en cono ordenada (%d naves)."), Flota.Num());
}

// ============================================================
//  VolverAAutonomo
// ============================================================

void ANavesUSFX_012026GameMode::VolverAAutonomo()
{
    for (ANaveFlota* Nave : Flota)
    {
        if (Nave) Nave->IniciarAutonomo();
    }

    UE_LOG(LogTemp, Log, TEXT("Flota: volviendo a movimiento autónomo."));
}