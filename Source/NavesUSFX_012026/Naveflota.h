// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NaveFlota.generated.h"

class UStaticMeshComponent;

// ----------------------------------------------------------------
//  Estados de comportamiento de cada nave
// ----------------------------------------------------------------
UENUM(BlueprintType)
enum class EEstadoNave : uint8
{
    Autonomo     UMETA(DisplayName = "Movimiento Autonomo"),
    FormarCono   UMETA(DisplayName = "Formando Cono hacia Pawn"),
    EnFormacion  UMETA(DisplayName = "En Formacion")
};

// ----------------------------------------------------------------
//  Tipos de movimiento autónomo (uno por nave, asignado al spawn)
// ----------------------------------------------------------------
UENUM(BlueprintType)
enum class EComportamiento : uint8
{
    Waypoints    UMETA(DisplayName = "Waypoints Aleatorios"),
    Circular     UMETA(DisplayName = "Orbita Circular"),
    Zigzag       UMETA(DisplayName = "Zigzag"),
    Espiral      UMETA(DisplayName = "Espiral"),
    Pendulo      UMETA(DisplayName = "Pendulo")
};

// ----------------------------------------------------------------
//  Clase NaveFlota
// ----------------------------------------------------------------
UCLASS(Blueprintable)
class NAVESUSFX_012026_API ANaveFlota : public AActor
{
    GENERATED_BODY()

public:
    ANaveFlota();

    // ── Componentes ─────────────────────────────────────────────

    UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "Mesh")
    UStaticMeshComponent* MallaNave;

    // ── Parámetros generales ─────────────────────────────────────

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flota")
    float Velocidad = 500.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flota")
    float VelocidadFormacion = 700.f;

    /** Tolerancia para considerar que la nave llegó a su destino en formación */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flota")
    float ToleranciaFormacion = 30.f;

    // ── Estado y comportamiento ──────────────────────────────────

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Flota")
    EEstadoNave Estado = EEstadoNave::Autonomo;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flota")
    EComportamiento Comportamiento = EComportamiento::Waypoints;

    // ── API pública llamada por el GameMode ──────────────────────

    /** Inicia la transición hacia la posición de formación en cono */
    void IniciarFormacion(FVector PosicionDestino);

    /** Vuelve al movimiento autónomo original */
    void IniciarAutonomo();

    // ── Overrides ────────────────────────────────────────────────

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

private:
    // ── Waypoints ────────────────────────────────────────────────
    TArray<FVector> PuntosRuta;
    int32           IndiceWaypoint = 0;
    float           Tolerancia = 80.f;

    void GenerarWaypoints();
    void TickWaypoints(float Dt);

    // ── Circular ─────────────────────────────────────────────────
    FVector CentroOrbita;
    float   RadioOrbita = 600.f;
    float   AnguloOrbita = 0.f;      // radianes acumulados
    float   VelAngular = 1.2f;     // rad/s

    void TickCircular(float Dt);

    // ── Zigzag ───────────────────────────────────────────────────
    FVector DireccionZigzag;
    float   TiempoZigzag = 0.f;
    float   PeriodoZigzag = 1.5f;     // segundos entre cambios

    void TickZigzag(float Dt);

    // ── Espiral ──────────────────────────────────────────────────
    FVector CentroEspiral;
    float   RadioEspiral = 100.f;
    float   AnguloEspiral = 0.f;
    float   ExpansionEspiral = 60.f;  // unidades/s de crecimiento del radio

    void TickEspiral(float Dt);

    // ── Péndulo ──────────────────────────────────────────────────
    FVector PuntoPenduloA;
    FVector PuntoPenduloB;
    bool    bHaciaB = true;

    void TickPendulo(float Dt);

    // ── Formación en cono ────────────────────────────────────────
    FVector PosicionFormacion;         // destino asignado por el GameMode

    void TickFormacion(float Dt);
};