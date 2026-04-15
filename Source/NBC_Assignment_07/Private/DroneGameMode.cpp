// Fill out your copyright notice in the Description page of Project Settings.


#include "DroneGameMode.h"
#include "DroneController.h"
#include "Drone.h"

ADroneGameMode::ADroneGameMode()
{
    DefaultPawnClass = ADrone::StaticClass();
    PlayerControllerClass = ADroneController::StaticClass();
}
