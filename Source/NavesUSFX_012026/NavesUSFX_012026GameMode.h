// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NavesUSFX_012026GameMode.generated.h"

class ANaveFlota;

// ----------------------------------------------------------------
//  Estados globales de la flota
// ----------------------------------------------------------------
UENUM(BlueprintType)
enum class EEstadoFlota : uint8
{
    Autonomo    UMETA(DisplayName = "Movimiento Autonomo"),
    FormarCono  UMETA(DisplayName = "Formando Cono"),
    EnFormacion UMETA(DisplayName = "En Formacion")
};

// ----------------------------------------------------------------
//  GameMode
// ----------------------------------------------------------------
UCLASS(MinimalAPI)
class ANavesUSFX_012026GameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANavesUSFX_012026GameMode();

    // ── Parámetros de la flota ───────────────────────────────────

    /** Número total de naves a spawnear (mínimo 20) */
    UPROPERTY(Category = "Flota", EditAnywhere, BlueprintReadWrite)
    int32 NumNaves = 20;

    /** Rango de spawn inicial (X e Y) */
    UPROPERTY(Category = "Flota", EditAnywhere, BlueprintReadWrite)
    float RangoSpawn = 1800.f;

    /** Segundos que las naves se mueven de forma autónoma */
    UPROPERTY(Category = "Flota", EditAnywhere, BlueprintReadWrite)
    float DuracionAutonomo = 5.f;

    /** Segundos que las naves permanecen en formación frente al Pawn */
    UPROPERTY(Category = "Flota", EditAnywhere, BlueprintReadWrite)
    float DuracionFormacion = 5.f;

    // ── Parámetros del cono de formación ────────────────────────

    /** Distancia desde el Pawn a la punta del cono */
    UPROPERTY(Category = "Flota|Cono", EditAnywhere, BlueprintReadWrite)
    float DistanciaCono = 400.f;

    /** Separación lateral entre naves dentro de cada fila */
    UPROPERTY(Category = "Flota|Cono", EditAnywhere, BlueprintReadWrite)
    float SeparacionLateral = 150.f;

    /** Separación en profundidad entre filas */
    UPROPERTY(Category = "Flota|Cono", EditAnywhere, BlueprintReadWrite)
    float SeparacionProfundidad = 200.f;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    // ── Contenedor de flota (mínimo 20 naves) ───────────────────
    TArray<ANaveFlota*> Flota;

    // ── Máquina de estados ───────────────────────────────────────
    EEstadoFlota EstadoFlota = EEstadoFlota::Autonomo;
    float        Temporizador = 0.f;

    // ── Métodos internos ─────────────────────────────────────────
    void SpawnearFlota();
    void OrdenarFormacionCono();
    void VolverAAutonomo();

    /** Genera posiciones en forma de cono frente al Pawn */
    TArray<FVector> CalcularPosicionesCono() const;
};