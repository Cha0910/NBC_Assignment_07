// Fill out your copyright notice in the Description page of Project Settings.


#include "DroneController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

ADroneController::ADroneController()
{
    DroneMappingContext = nullptr;
    IA_Move = nullptr;
    IA_Thrust = nullptr;
    IA_Look = nullptr;
    IA_Yaw = nullptr;
}

void ADroneController::BeginPlay()
{
    Super::BeginPlay();
    if(ULocalPlayer* LocalPlayer = GetLocalPlayer())
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
        {
            if (DroneMappingContext)
            {
                Subsystem->AddMappingContext(DroneMappingContext, 0);
            }
        }
    }
}
