// Copyright Epic Games, Inc. All Rights Reserved.

#include "NaveFlota.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

// ============================================================
//  Constructor
// ============================================================

ANaveFlota::ANaveFlota()
{
    PrimaryActorTick.bCanEverTick = true;

    MallaNave = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MallaNave"));
    RootComponent = MallaNave;
    MallaNave->SetCollisionProfileName(TEXT("OverlapAll"));

    // Misma malla que el Enemigo
    static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaAsset(
        TEXT("StaticMesh'/Game/StarterContent/Shapes/Shape_Torus.Shape_Torus'"));
    if (MallaAsset.Succeeded())
    {
        MallaNave->SetStaticMesh(MallaAsset.Object);
    }
}

// ============================================================
//  BeginPlay
// ============================================================

void ANaveFlota::BeginPlay()
{
    Super::BeginPlay();

    const FVector Origen = GetActorLocation();

    switch (Comportamiento)
    {
        // ── Waypoints ──────────────────────────────────────────────
    case EComportamiento::Waypoints:
        GenerarWaypoints();
        break;

        // ── Circular ───────────────────────────────────────────────
    case EComportamiento::Circular:
        CentroOrbita = Origen;
        RadioOrbita = FMath::RandRange(400.f, 900.f);
        VelAngular = FMath::RandRange(0.6f, 1.8f)
            * (FMath::RandBool() ? 1.f : -1.f);  // horario / antihorario
        AnguloOrbita = FMath::RandRange(0.f, 2.f * PI);
        break;

        // ── Zigzag ─────────────────────────────────────────────────
    case EComportamiento::Zigzag:
        DireccionZigzag = FVector(FMath::RandRange(-1.f, 1.f),
            FMath::RandRange(-1.f, 1.f), 0.f).GetSafeNormal();
        PeriodoZigzag = FMath::RandRange(0.8f, 2.5f);
        TiempoZigzag = 0.f;
        break;

        // ── Espiral ────────────────────────────────────────────────
    case EComportamiento::Espiral:
        CentroEspiral = Origen;
        RadioEspiral = 50.f;
        AnguloEspiral = FMath::RandRange(0.f, 2.f * PI);
        ExpansionEspiral = FMath::RandRange(30.f, 80.f);
        break;

        // ── Péndulo ────────────────────────────────────────────────
    case EComportamiento::Pendulo:
        PuntoPenduloA = Origen + FVector(FMath::RandRange(400.f, 900.f), 0.f, 0.f);
        PuntoPenduloB = Origen + FVector(-FMath::RandRange(400.f, 900.f), 0.f, 0.f);
        bHaciaB = true;
        break;
    }
}

// ============================================================
//  Tick
// ============================================================

void ANaveFlota::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    switch (Estado)
    {
    case EEstadoNave::Autonomo:
        switch (Comportamiento)
        {
        case EComportamiento::Waypoints: TickWaypoints(DeltaTime); break;
        case EComportamiento::Circular:  TickCircular(DeltaTime); break;
        case EComportamiento::Zigzag:    TickZigzag(DeltaTime); break;
        case EComportamiento::Espiral:   TickEspiral(DeltaTime); break;
        case EComportamiento::Pendulo:   TickPendulo(DeltaTime); break;
        }
        break;

        // Mientras se desplaza hacia la formación
    case EEstadoNave::FormarCono:
        TickFormacion(DeltaTime);
        break;

        // Ya llegó, espera quieta en su posición
    case EEstadoNave::EnFormacion:
        break;
    }
}

// ============================================================
//  API pública
// ============================================================

void ANaveFlota::IniciarFormacion(FVector PosicionDestino)
{
    PosicionFormacion = PosicionDestino;
    Estado = EEstadoNave::FormarCono;
}

void ANaveFlota::IniciarAutonomo()
{
    Estado = EEstadoNave::Autonomo;

    // Re-anclar comportamientos dependientes de posición actual
    const FVector Pos = GetActorLocation();

    switch (Comportamiento)
    {
    case EComportamiento::Circular:
        CentroOrbita = Pos;
        AnguloOrbita = 0.f;
        break;
    case EComportamiento::Espiral:
        CentroEspiral = Pos;
        RadioEspiral = 50.f;
        AnguloEspiral = 0.f;
        break;
    case EComportamiento::Waypoints:
        GenerarWaypoints();   // nueva ruta desde posición actual
        break;
    default:
        break;
    }
}

// ============================================================
//  COMPORTAMIENTOS AUTÓNOMOS
// ============================================================

// ── Waypoints ─────────────────────────────────────────────────

void ANaveFlota::GenerarWaypoints()
{
    PuntosRuta.Empty();
    const float Z = GetActorLocation().Z;
    for (int32 i = 0; i < 10; ++i)
    {
        PuntosRuta.Add(FVector(
            FMath::RandRange(-2000.f, 2000.f),
            FMath::RandRange(-2000.f, 2000.f),
            Z));
    }
    IndiceWaypoint = 0;
}

void ANaveFlota::TickWaypoints(float Dt)
{
    if (PuntosRuta.Num() == 0) return;

    const FVector Actual = GetActorLocation();
    const FVector Destino = PuntosRuta[IndiceWaypoint];

    if (FVector::Dist(Actual, Destino) <= Tolerancia)
    {
        IndiceWaypoint = (IndiceWaypoint + 1) % PuntosRuta.Num();
    }
    else
    {
        const FVector Dir = (Destino - Actual).GetSafeNormal();
        SetActorLocationAndRotation(Actual + Dir * Velocidad * Dt, Dir.Rotation());
    }
}

// ── Circular ──────────────────────────────────────────────────

void ANaveFlota::TickCircular(float Dt)
{
    AnguloOrbita += VelAngular * Dt;

    const FVector NuevaPosicion(
        CentroOrbita.X + RadioOrbita * FMath::Cos(AnguloOrbita),
        CentroOrbita.Y + RadioOrbita * FMath::Sin(AnguloOrbita),
        CentroOrbita.Z);

    const FVector Tangente = FVector(
        -FMath::Sin(AnguloOrbita),
        FMath::Cos(AnguloOrbita),
        0.f) * FMath::Sign(VelAngular);

    SetActorLocationAndRotation(NuevaPosicion, Tangente.Rotation());
}

// ── Zigzag ────────────────────────────────────────────────────

void ANaveFlota::TickZigzag(float Dt)
{
    TiempoZigzag += Dt;
    if (TiempoZigzag >= PeriodoZigzag)
    {
        TiempoZigzag = 0.f;
        // Reflejar aleatoriamente X o Y
        if (FMath::RandBool()) DireccionZigzag.X *= -1.f;
        else                   DireccionZigzag.Y *= -1.f;
        DireccionZigzag = DireccionZigzag.GetSafeNormal();
    }

    const FVector Nueva = GetActorLocation() + DireccionZigzag * Velocidad * Dt;
    SetActorLocationAndRotation(Nueva, DireccionZigzag.Rotation());
}

// ── Espiral ───────────────────────────────────────────────────

void ANaveFlota::TickEspiral(float Dt)
{
    AnguloEspiral += 1.5f * Dt;                   // velocidad angular fija
    RadioEspiral += ExpansionEspiral * Dt;

    // Reiniciar cuando la espiral es demasiado grande
    if (RadioEspiral > 2000.f)
    {
        RadioEspiral = 50.f;
        AnguloEspiral = 0.f;
        CentroEspiral = GetActorLocation();
    }

    const FVector NuevaPosicion(
        CentroEspiral.X + RadioEspiral * FMath::Cos(AnguloEspiral),
        CentroEspiral.Y + RadioEspiral * FMath::Sin(AnguloEspiral),
        CentroEspiral.Z);

    const FVector Dir = (NuevaPosicion - GetActorLocation()).GetSafeNormal();
    SetActorLocationAndRotation(NuevaPosicion, Dir.Rotation());
}

// ── Péndulo ───────────────────────────────────────────────────

void ANaveFlota::TickPendulo(float Dt)
{
    const FVector Destino = bHaciaB ? PuntoPenduloB : PuntoPenduloA;
    const FVector Actual = GetActorLocation();

    if (FVector::Dist(Actual, Destino) <= Tolerancia)
    {
        bHaciaB = !bHaciaB;
    }
    else
    {
        const FVector Dir = (Destino - Actual).GetSafeNormal();
        SetActorLocationAndRotation(Actual + Dir * Velocidad * Dt, Dir.Rotation());
    }
}

// ============================================================
//  DESPLAZAMIENTO HACIA FORMACIÓN (en forma de cono)
// ============================================================

void ANaveFlota::TickFormacion(float Dt)
{
    const FVector Actual = GetActorLocation();
    const float   Dist = FVector::Dist(Actual, PosicionFormacion);

    if (Dist <= ToleranciaFormacion)
    {
        SetActorLocation(PosicionFormacion);
        Estado = EEstadoNave::EnFormacion;
        return;
    }

    const FVector Dir = (PosicionFormacion - Actual).GetSafeNormal();
    SetActorLocationAndRotation(Actual + Dir * VelocidadFormacion * Dt, Dir.Rotation());
}