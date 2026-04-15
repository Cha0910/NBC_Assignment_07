// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "Drone.generated.h"

class UBoxComponent;
class USkeletalMeshComponent;
class USpringArmComponent;
class UCameraComponent;

UCLASS()
class NBC_ASSIGNMENT_07_API ADrone : public APawn
{
	GENERATED_BODY()

public:
	ADrone();

protected:
    // Components
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Components")
    UBoxComponent* BoxComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Components")
    USkeletalMeshComponent* BodyComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Components")
    TArray<UStaticMeshComponent*> WingComponents;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Components")
    USpringArmComponent* SpringArmComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Components")
    UCameraComponent* CameraComponent;

    // Physics
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Movement")
    float ThrustPower;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Movement")
    float Gravity;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Movement")
    float Drag;

    // Rotation
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Rotation")
    float RotationPower;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Rotation")
    float RotationDamping;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Rotation")
    float RecoverRotationSpeed;

    // Ground
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone|Ground")
    bool bIsGrounded;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Ground")
    float GroundCheckDistance;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Ground")
    float GroundedMaxSpeed;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Ground")
    float GroundMovePower;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Ground")
    float GroundedFriction;

    // Visuals, Camera
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Visuals")
    float VisualWingRotationSpeed;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drone|Camera")
    float LookSensitivity;

private:
    // Velocity
    FVector Velocity;
    FRotator RotationVelocity;

    // Camera
    FRotator CameraRotation;
    float MaxCameraPitch;
    float MinCameraPitch;

    // Inputs
    FVector2D MovementInput;
    float ThrustInput;
    float YawInput;
    float YawStrength;

    // Wings
    TArray<float> CurrentWingsRPM;
    TArray<float> TargetWingsRPM;

	virtual void BeginPlay() override;

    void Move(const FInputActionValue& Value);
    void Thrust(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Yaw(const FInputActionValue& Value);
    void UpdateWingsRPM(float DeltaTime);
    void UpdateWingsVisuals(float DeltaTime);
    void UpdateRotation(float DeltaTime);
    void UpdateLocation(float DeltaTime);
    void ResetInputs();

    void CheckGrounded();
    void AirboneMovement(float DeltaTime);
    void AirboneRotation(float DeltaTime);
    void GroundedMovement(float DeltaTime);
    void GroundedRotation(float DeltaTime);

public:	
	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

};
