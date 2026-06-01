// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Enemigo.generated.h"

class UStaticMeshComponent;

UCLASS(Blueprintable)
class NAVESUSFX_012026_API AEnemigo : public AActor
{
	GENERATED_BODY()

public:
	AEnemigo();

	// -------------------------------------------------------
	// Componentes
	// -------------------------------------------------------

	/** Malla visual del enemigo */
	UPROPERTY(Category = Mesh, VisibleDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* MallaEnemigo;

	// -------------------------------------------------------
	// Parámetros editables desde el Editor / Blueprint
	// -------------------------------------------------------

	/** Velocidad de desplazamiento (unidades/s) */
	UPROPERTY(Category = "Enemigo|Movimiento", EditAnywhere, BlueprintReadWrite)
	float VelocidadMovimiento = 600.0f;

	/** Distancia mínima para considerar un waypoint alcanzado */
	UPROPERTY(Category = "Enemigo|Movimiento", EditAnywhere, BlueprintReadWrite)
	float Tolerancia = 80.0f;

	/** Límite inferior del área de patrullaje (X, Y) */
	UPROPERTY(Category = "Enemigo|Movimiento", EditAnywhere, BlueprintReadWrite)
	FVector LimiteMin = FVector(-2000.f, -2000.f, 0.f);

	/** Límite superior del área de patrullaje (X, Y) */
	UPROPERTY(Category = "Enemigo|Movimiento", EditAnywhere, BlueprintReadWrite)
	FVector LimiteMax = FVector(2000.f, 2000.f, 0.f);

	/** Número de waypoints aleatorios que se generan al inicio */
	UPROPERTY(Category = "Enemigo|Movimiento", EditAnywhere, BlueprintReadWrite)
	int32 NumWaypoints = 8;

	// -------------------------------------------------------
	// Overrides del ciclo de vida
	// -------------------------------------------------------

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// -------------------------------------------------------
	// Accesores
	// -------------------------------------------------------

	FORCEINLINE UStaticMeshComponent* GetMallaEnemigo() const { return MallaEnemigo; }

private:
	// -------------------------------------------------------
	// Estado interno de navegación
	// -------------------------------------------------------

	/** Lista de puntos de ruta generados aleatoriamente */
	TArray<FVector> PuntosRuta;

	/** Índice del waypoint hacia el que se dirige actualmente */
	int32 IndiceActual = 0;

	/** Genera los waypoints aleatorios dentro de los límites configurados */
	void GenerarWaypoints();
};