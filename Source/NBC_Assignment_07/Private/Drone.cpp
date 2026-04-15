// Fill out your copyright notice in the Description page of Project Settings.

#include "Drone.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "DroneController.h"

// Sets default values
ADrone::ADrone()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

    // Components
	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComponent"));
	RootComponent = BoxComponent;
    if(BoxComponent)
    {
        BoxComponent->SetBoxExtent(FVector(35.0f, 45.0f, 17.0f)); 
        BoxComponent->SetSimulatePhysics(false);
        BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        BoxComponent->SetCollisionProfileName(TEXT("Pawn"));
    }

    BodyComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyComponent"));
    BodyComponent->SetupAttachment(RootComponent);
    if(BodyComponent)
    {
        BodyComponent->SetSimulatePhysics(false);
        BodyComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }

	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComponent"));
	SpringArmComponent->SetupAttachment(RootComponent);

    if (SpringArmComponent)
    {
        SpringArmComponent->TargetArmLength = 300.0f;		    // Adjust the camera distance
        SpringArmComponent->SetRelativeRotation(FRotator(-20.0f, 0.0f, 0.0f)); 
        SpringArmComponent->bUsePawnControlRotation = false;
        SpringArmComponent->bInheritPitch = false;
        SpringArmComponent->bInheritYaw = false;
        SpringArmComponent->bInheritRoll = false;
    }
	
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(SpringArmComponent, USpringArmComponent::SocketName); // Attach the camera to the end of the spring arm

    TArray<FName> SocketNames = { TEXT("WingSocket_FL"), TEXT("WingSocket_FR"), TEXT("WingSocket_BL"), TEXT("WingSocket_BR") };

    for (int32 i = 0; i < 4; i++)
    {
        FName Name = *FString::Printf(TEXT("Wing_%d"), i);
        UStaticMeshComponent* Wing = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        if(Wing)
        {
            Wing->SetSimulatePhysics(false);
            Wing->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Wing->SetupAttachment(BodyComponent, SocketNames[i]);
            WingComponents.Add(Wing);
        }
    }

    // Inputs
    MovementInput = FVector2D::ZeroVector;
    ThrustInput = 0.0f;
    YawInput = 0.0f;
    YawStrength = 30.0f;

    // Wings
    CurrentWingsRPM.Init(0.0f, 4);
    TargetWingsRPM.Init(0.0f, 4);
    VisualWingRotationSpeed = 12000.0f;

    // Physics
    ThrustPower = 500.0f;
    Gravity = 980.0f;
    Drag = 0.5f;

    // Rotation
    RotationPower = 100.0f;
    RotationDamping = 10.0f;
    RecoverRotationSpeed = 4.0f;

    // Ground
    bIsGrounded = false;
    GroundCheckDistance = 18.0f;
    GroundedMaxSpeed = 500.0f;
    GroundMovePower = 500.0f;
    GroundedFriction = 5.0f;

    // Camera
    LookSensitivity = 0.5f;
    CameraRotation = FRotator(-20.0f, 0.0f, 0.0f);
    MaxCameraPitch = 80.0f;
    MinCameraPitch = -80.0f;
}

// Called when the game starts or when spawned
void ADrone::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ADrone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
    CheckGrounded();
    UpdateWingsRPM(DeltaTime);
    UpdateWingsVisuals(DeltaTime);
    UpdateRotation(DeltaTime);
    UpdateLocation(DeltaTime);
    ResetInputs();
}

void ADrone::UpdateWingsRPM(float DeltaTime)
{
    float InterpSpeed = 5.0f;
    float Hover = 0.5f;
    float Thrust = ThrustInput * 0.15f;
    float Pitch = MovementInput.Y * 0.2f;
    float Roll = MovementInput.X * 0.2f;
    float Yaw = YawInput * 0.1f;
    float ClampMin =  0.1f;

    if(bIsGrounded)
    {
        Hover = 0.0f;
        Thrust = ThrustInput * 0.15f;
        Pitch = 0.0f;
        Roll = 0.0f;
        Yaw = YawInput * 0.2f;
        InterpSpeed = 0.75f;
        ClampMin = 0.0f;
    }

    TargetWingsRPM[0] = Hover + Thrust - Pitch + Roll + Yaw; // Front Left
    TargetWingsRPM[1] = Hover + Thrust - Pitch - Roll - Yaw; // Front Right
    TargetWingsRPM[2] = Hover + Thrust + Pitch + Roll - Yaw; // Back Left
    TargetWingsRPM[3] = Hover + Thrust + Pitch - Roll + Yaw; // Back Right

    for (int32 i = 0; i < TargetWingsRPM.Num(); i++)
    {
        TargetWingsRPM[i] = FMath::Clamp(TargetWingsRPM[i], ClampMin, 1.0f);
        CurrentWingsRPM[i] = FMath::FInterpTo(CurrentWingsRPM[i], TargetWingsRPM[i], DeltaTime, InterpSpeed);
    }
}

void ADrone::UpdateWingsVisuals(float DeltaTime)
{
    for(int32 i = 0; i < WingComponents.Num(); i++)
    {
        float Direction = (i == 1 || i == 2) ? -1.0f : 1.0f;
        if(WingComponents[i])
        {
            FRotator CurrentRotation = WingComponents[i]->GetRelativeRotation();
            CurrentRotation.Yaw += CurrentWingsRPM[i] * VisualWingRotationSpeed * Direction * DeltaTime;
            WingComponents[i]->SetRelativeRotation(CurrentRotation);
        }
    }
}

void ADrone::UpdateRotation(float DeltaTime)
{
    if(bIsGrounded)
    {
        GroundedRotation(DeltaTime);
    }
    else
    {
        AirboneRotation(DeltaTime);
    }

    AddActorLocalRotation(RotationVelocity * DeltaTime);
}

void ADrone::UpdateLocation(float DeltaTime)
{
    Velocity += FVector(0.0f, 0.0f, -Gravity) * DeltaTime;

    if(bIsGrounded)
    {
        GroundedMovement(DeltaTime);
    }
    if (!bIsGrounded || ThrustInput > 0.0f)
    {
        AirboneMovement(DeltaTime);
    }

    AddActorWorldOffset(Velocity * DeltaTime, true);
}

void ADrone::ResetInputs()
{
    MovementInput = FVector2D::ZeroVector;
    ThrustInput = 0.0f;
    YawInput = 0.0f;
}

void ADrone::CheckGrounded()
{
    FVector Start = GetActorLocation();
    FVector End = Start - FVector(0.0f, 0.0f, GroundCheckDistance);
    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(this);
    bIsGrounded = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams);
}

void ADrone::AirboneMovement(float DeltaTime)
{
    float TotalRPM = 0.0f;
    for (float RPM : CurrentWingsRPM)
    {
        TotalRPM += RPM;
    }

    FVector ThrustDirection = GetActorUpVector();
    FVector ThrustForce = ThrustDirection * TotalRPM * ThrustPower;
    Velocity += ThrustForce * DeltaTime;

    if(!bIsGrounded)
    {
        Velocity -= Velocity * Drag * DeltaTime;
    }
}

void ADrone::AirboneRotation(float DeltaTime)
{
    float PitchTorque = (CurrentWingsRPM[0] + CurrentWingsRPM[1]) - (CurrentWingsRPM[2] + CurrentWingsRPM[3]);
    float RollTorque = (CurrentWingsRPM[0] + CurrentWingsRPM[2]) - (CurrentWingsRPM[1] + CurrentWingsRPM[3]);
    float YawTorque = (CurrentWingsRPM[0] + CurrentWingsRPM[3]) - (CurrentWingsRPM[1] + CurrentWingsRPM[2]);

    RotationVelocity.Pitch += PitchTorque * RotationPower * DeltaTime;
    RotationVelocity.Roll += RollTorque * RotationPower * DeltaTime;

    if (!FMath::IsNearlyZero(YawInput))
    {
        RotationVelocity.Yaw += YawTorque * RotationPower * YawStrength * DeltaTime;
    }

    RotationVelocity -= RotationVelocity * RotationDamping * DeltaTime;

    FRotator CurrentRotation = GetActorRotation();
    RotationVelocity.Pitch += -CurrentRotation.Pitch * RecoverRotationSpeed * DeltaTime;
    RotationVelocity.Roll += -CurrentRotation.Roll * RecoverRotationSpeed * DeltaTime;
}

void ADrone::GroundedMovement(float DeltaTime)
{
    Velocity.Z = 0.0f;

    FVector Direction = GetActorForwardVector() * MovementInput.Y + GetActorRightVector() * MovementInput.X;

    if (!Direction.IsNearlyZero())
    {
        Direction.Normalize();
        Velocity += Direction * GroundMovePower * DeltaTime;
        Velocity = Velocity.GetClampedToMaxSize(GroundedMaxSpeed);
    }

    else
    {
        Velocity -= Velocity * GroundedFriction * DeltaTime;
    }
}

void ADrone::GroundedRotation(float DeltaTime)
{
    float YawTorque = (CurrentWingsRPM[0] + CurrentWingsRPM[3]) - (CurrentWingsRPM[1] + CurrentWingsRPM[2]);

    if (!FMath::IsNearlyZero(YawInput))
    {
        RotationVelocity.Yaw += YawTorque * RotationPower * YawStrength * DeltaTime;
    }
    RotationVelocity.Yaw -= RotationVelocity.Yaw * RotationDamping * DeltaTime;

    RotationVelocity.Pitch = 0.0f;
    RotationVelocity.Roll = 0.0f;
}

// Called to bind functionality to input
void ADrone::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (ADroneController* DroneController = Cast<ADroneController>(GetController()))
        {
            if (DroneController->IA_Move)
            {
                EnhancedInputComponent->BindAction(DroneController->IA_Move, ETriggerEvent::Triggered, this, &ADrone::Move);
            }

            if (DroneController->IA_Thrust)
            {
                EnhancedInputComponent->BindAction(DroneController->IA_Thrust, ETriggerEvent::Triggered, this, &ADrone::Thrust);
            }

            if (DroneController->IA_Look)
            {
                EnhancedInputComponent->BindAction(DroneController->IA_Look, ETriggerEvent::Triggered, this, &ADrone::Look);
            }

            if (DroneController->IA_Yaw)
            {
                EnhancedInputComponent->BindAction(DroneController->IA_Yaw, ETriggerEvent::Triggered, this, &ADrone::Yaw);
            }
        }
    }
}

void ADrone::Move(const FInputActionValue& Value)
{
    FVector2D MovementVector = Value.Get<FVector2D>();

    if(!MovementVector.IsNearlyZero())
    {
        MovementInput = MovementVector;
    }
}

void ADrone::Thrust(const FInputActionValue& Value)
{
    float ThrustValue = Value.Get<float>();
    if(!FMath::IsNearlyZero(ThrustValue))
    {
        ThrustInput = ThrustValue;
    }
}

void ADrone::Look(const FInputActionValue& Value)
{
    FVector2D LookVector = Value.Get<FVector2D>();

    if(!LookVector.IsNearlyZero())
    {
        CameraRotation.Pitch = FMath::Clamp(CameraRotation.Pitch - LookVector.Y * LookSensitivity, MinCameraPitch, MaxCameraPitch);
        CameraRotation.Yaw += LookVector.X * LookSensitivity;

        if (SpringArmComponent)
        {
            SpringArmComponent->SetRelativeRotation(CameraRotation);
        }
    }
}

void ADrone::Yaw(const FInputActionValue& Value)
{
    float YawValue = Value.Get<float>();

    if(!FMath::IsNearlyZero(YawValue))
    {
        YawInput = YawValue;
    }
}


