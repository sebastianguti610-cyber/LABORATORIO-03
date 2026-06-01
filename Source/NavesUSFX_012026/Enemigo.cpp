// Copyright Epic Games, Inc. All Rights Reserved.

#include "Enemigo.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

// ============================================================
//  Constructor
// ============================================================

AEnemigo::AEnemigo()
{
	PrimaryActorTick.bCanEverTick = true;

	// --- Crear y registrar la malla ---
	MallaEnemigo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MallaEnemigo"));
	RootComponent = MallaEnemigo;

	// Usar el Torus del StarterContent como placeholder visual.
	// Cámbialo en el editor o en un Blueprint derivado por la malla real del enemigo.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MallaAsset(
		TEXT("StaticMesh'/Game/StarterContent/Shapes/Shape_Torus.Shape_Torus'"));

	if (MallaAsset.Succeeded())
	{
		MallaEnemigo->SetStaticMesh(MallaAsset.Object);
	}

	// Sin colisión con el mundo (el proyectil del jugador la manejará por separado)
	MallaEnemigo->SetCollisionProfileName(TEXT("OverlapAll"));
}

// ============================================================
//  BeginPlay
// ============================================================

void AEnemigo::BeginPlay()
{
	Super::BeginPlay();
	GenerarWaypoints();
}

// ============================================================
//  Tick  –  lógica de movimiento
// ============================================================

void AEnemigo::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Guardia: necesitamos al menos un punto de destino
	if (PuntosRuta.Num() == 0)
	{
		return;
	}

	const FVector UbicacionActual = GetActorLocation();
	const FVector UbicacionDestino = PuntosRuta[IndiceActual];

	const float Distancia = FVector::Dist(UbicacionActual, UbicacionDestino);

	if (Distancia <= Tolerancia)
	{
		// ── Waypoint alcanzado → avanzar al siguiente (cíclico) ──
		IndiceActual = (IndiceActual + 1) % PuntosRuta.Num();
	}
	else
	{
		// ── Avanzar en línea recta hacia el destino ──
		const FVector Direccion = (UbicacionDestino - UbicacionActual).GetSafeNormal();
		const FVector NuevaPosicion = UbicacionActual + Direccion * VelocidadMovimiento * DeltaTime;

		// Orientar el actor en la dirección de movimiento
		const FRotator NuevaRotacion = Direccion.Rotation();
		SetActorLocationAndRotation(NuevaPosicion, NuevaRotacion);
	}
}

// ============================================================
//  GenerarWaypoints  –  crea la ruta aleatoria
// ============================================================

void AEnemigo::GenerarWaypoints()
{
	PuntosRuta.Empty();

	// La altura (Z) se fija a la del spawn para mantenerse en el plano de juego
	const float AlturaFija = GetActorLocation().Z;

	for (int32 i = 0; i < NumWaypoints; ++i)
	{
		const float X = FMath::RandRange(LimiteMin.X, LimiteMax.X);
		const float Y = FMath::RandRange(LimiteMin.Y, LimiteMax.Y);
		PuntosRuta.Add(FVector(X, Y, AlturaFija));
	}

	// Siempre empezar desde el waypoint 0
	IndiceActual = 0;

	UE_LOG(LogTemp, Log, TEXT("AEnemigo [%s] → %d waypoints generados."),
		*GetName(), PuntosRuta.Num());
}