#include "Commands/UmgMcpEditorCommands.h"
#include "Commands/UmgMcpCommonUtils.h"
#include "Editor.h"
#include "EditorViewportClient.h"
#include "LevelEditorViewport.h"
#include "ImageUtils.h"
#include "HighResScreenshot.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "GameFramework/Actor.h"
#include "Engine/Selection.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "EditorSubsystem.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "EditorAssetLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Commands/UmgMcpBlueprintCommands.h"
// Clean screenshot includes
#include "Blueprint/UserWidget.h"
#include "WidgetBlueprint.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"
#include "Slate/WidgetRenderer.h"

FUmgMcpEditorCommands::FUmgMcpEditorCommands()
{
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params)
{
    // Actor manipulation commands
    if (CommandType == TEXT("get_actors_in_level"))
    {
        return HandleGetActorsInLevel(Params);
    }
    else if (CommandType == TEXT("find_actors_by_name"))
    {
        return HandleFindActorsByName(Params);
    }
    else if (CommandType == TEXT("spawn_actor"))
    {
        return HandleSpawnActor(Params);
    }
    else if (CommandType == TEXT("delete_actor"))
    {
        return HandleDeleteActor(Params);
    }
    else if (CommandType == TEXT("set_actor_transform"))
    {
        return HandleSetActorTransform(Params);
    }
    // Blueprint actor spawning
    else if (CommandType == TEXT("spawn_blueprint_actor"))
    {
        return HandleSpawnBlueprintActor(Params);
    }
    // Asset Registry
    else if (CommandType == TEXT("refresh_asset_registry"))
    {
        return HandleRefreshAssetRegistry(Params);
    }
    // Screenshot commands
    else if (CommandType == TEXT("take_screenshot"))
    {
        return HandleTakeScreenshot(Params);
    }
    else if (CommandType == TEXT("take_umg_screenshot"))
    {
        return HandleTakeUMGScreenshot(Params);
    }
    else if (CommandType == TEXT("take_clean_screenshot"))
    {
        return HandleTakeCleanScreenshot(Params);
    }
    
    return FUmgMcpCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown editor command: %s"), *CommandType));
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleGetActorsInLevel(const TSharedPtr<FJsonObject>& Params)
{
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    TArray<TSharedPtr<FJsonValue>> ActorArray;
    for (AActor* Actor : AllActors)
    {
        if (Actor)
        {
            ActorArray.Add(FUmgMcpCommonUtils::ActorToJson(Actor));
        }
    }
    
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("actors"), ActorArray);
    
    return ResultObj;
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleFindActorsByName(const TSharedPtr<FJsonObject>& Params)
{
    FString Pattern;
    if (!Params->TryGetStringField(TEXT("pattern"), Pattern))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'pattern' parameter"));
    }
    
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    TArray<TSharedPtr<FJsonValue>> MatchingActors;
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName().Contains(Pattern))
        {
            MatchingActors.Add(FUmgMcpCommonUtils::ActorToJson(Actor));
        }
    }
    
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("actors"), MatchingActors);
    
    return ResultObj;
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleSpawnActor(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString ActorType;
    if (!Params->TryGetStringField(TEXT("type"), ActorType))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'type' parameter"));
    }

    // Get actor name (required parameter)
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Get optional transform parameters
    FVector Location(0.0f, 0.0f, 0.0f);
    FRotator Rotation(0.0f, 0.0f, 0.0f);
    FVector Scale(1.0f, 1.0f, 1.0f);

    if (Params->HasField(TEXT("location")))
    {
        Location = FUmgMcpCommonUtils::GetVectorFromJson(Params, TEXT("location"));
    }
    if (Params->HasField(TEXT("rotation")))
    {
        Rotation = FUmgMcpCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"));
    }
    if (Params->HasField(TEXT("scale")))
    {
        Scale = FUmgMcpCommonUtils::GetVectorFromJson(Params, TEXT("scale"));
    }

    // Create the actor based on type
    AActor* NewActor = nullptr;
    UWorld* World = GEditor->GetEditorWorldContext().World();

    if (!World)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to get editor world"));
    }

    // Check if an actor with this name already exists
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            return FUmgMcpCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor with name '%s' already exists"), *ActorName));
        }
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.Name = *ActorName;

    if (ActorType == TEXT("StaticMeshActor"))
    {
        AStaticMeshActor* NewMeshActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Location, Rotation, SpawnParams);
        if (NewMeshActor)
        {
            // Check for an optional static_mesh parameter to assign a mesh
            FString MeshPath;
            if (Params->TryGetStringField(TEXT("static_mesh"), MeshPath))
            {
                UStaticMesh* Mesh = Cast<UStaticMesh>(UEditorAssetLibrary::LoadAsset(MeshPath));
                if (Mesh)
                {
                    NewMeshActor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
                }
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("Could not find static mesh at path: %s"), *MeshPath);
                }
            }
        }
        NewActor = NewMeshActor;
    }
    else if (ActorType == TEXT("PointLight"))
    {
        NewActor = World->SpawnActor<APointLight>(APointLight::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("SpotLight"))
    {
        NewActor = World->SpawnActor<ASpotLight>(ASpotLight::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("DirectionalLight"))
    {
        NewActor = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("CameraActor"))
    {
        NewActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Location, Rotation, SpawnParams);
    }
    else
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown actor type: %s"), *ActorType));
    }

    if (NewActor)
    {
        // Set scale (since SpawnActor only takes location and rotation)
        FTransform Transform = NewActor->GetTransform();
        Transform.SetScale3D(Scale);
        NewActor->SetActorTransform(Transform);

        // Return the created actor's details
        return FUmgMcpCommonUtils::ActorToJsonObject(NewActor, true);
    }

    return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to create actor"));
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleDeleteActor(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            // Store actor info before deletion for the response
            TSharedPtr<FJsonObject> ActorInfo = FUmgMcpCommonUtils::ActorToJsonObject(Actor);
            
            // Delete the actor
            Actor->Destroy();
            
            TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
            ResultObj->SetObjectField(TEXT("deleted_actor"), ActorInfo);
            return ResultObj;
        }
    }
    
    return FUmgMcpCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleSetActorTransform(const TSharedPtr<FJsonObject>& Params)
{
    // Get actor name
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Find the actor
    AActor* TargetActor = nullptr;
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            TargetActor = Actor;
            break;
        }
    }

    if (!TargetActor)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    // Get transform parameters
    FTransform NewTransform = TargetActor->GetTransform();

    if (Params->HasField(TEXT("location")))
    {
        NewTransform.SetLocation(FUmgMcpCommonUtils::GetVectorFromJson(Params, TEXT("location")));
    }
    if (Params->HasField(TEXT("rotation")))
    {
        NewTransform.SetRotation(FQuat(FUmgMcpCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"))));
    }
    if (Params->HasField(TEXT("scale")))
    {
        NewTransform.SetScale3D(FUmgMcpCommonUtils::GetVectorFromJson(Params, TEXT("scale")));
    }

    // Set the new transform
    TargetActor->SetActorTransform(NewTransform);

    // Return updated actor info
    return FUmgMcpCommonUtils::ActorToJsonObject(TargetActor, true);
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleSpawnBlueprintActor(const TSharedPtr<FJsonObject>& Params)
{
    // This function will now correctly call the implementation in BlueprintCommands
    FUmgMcpBlueprintCommands BlueprintCommands;
    return BlueprintCommands.HandleCommand(TEXT("spawn_blueprint_actor"), Params);
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleRefreshAssetRegistry(const TSharedPtr<FJsonObject>& Params)
{
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();
    
    // Scan all paths
    TArray<FString> PathsToScan;
    PathsToScan.Add(TEXT("/Game"));
    AssetRegistry.ScanPathsSynchronous(PathsToScan, true);
    
    // Also search for specific files if requested
    if (Params->HasField(TEXT("paths")))
    {
        const TArray<TSharedPtr<FJsonValue>>* PathsArray;
        if (Params->TryGetArrayField(TEXT("paths"), PathsArray))
        {
            TArray<FString> SpecificPaths;
            for (const TSharedPtr<FJsonValue>& Value : *PathsArray)
            {
                SpecificPaths.Add(Value->AsString());
            }
            AssetRegistry.ScanPathsSynchronous(SpecificPaths, true);
        }
    }
    
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("refreshed"), true);
    ResultObj->SetStringField(TEXT("message"), TEXT("Asset Registry refreshed successfully"));
    
    return ResultObj;
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleTakeScreenshot(const TSharedPtr<FJsonObject>& Params)
{
    // Extract parameters
    FString OutputPath;
    int32 Width = 1920;
    int32 Height = 1080;
    FString Format = TEXT("PNG");
    
    if (!Params->TryGetStringField(TEXT("output_path"), OutputPath))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'output_path' parameter"));
    }
    
    // Get width and height as doubles first (JSON number type)
    double TempWidth = 1920.0;
    double TempHeight = 1080.0;
    Params->TryGetNumberField(TEXT("width"), TempWidth);
    Params->TryGetNumberField(TEXT("height"), TempHeight);
    Width = static_cast<int32>(TempWidth);
    Height = static_cast<int32>(TempHeight);
    
    Params->TryGetStringField(TEXT("format"), Format);
    
    // Validate output path
    if (OutputPath.IsEmpty())
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("'output_path' cannot be empty"));
    }
    
    // Get active viewport
    FViewport* Viewport = GEditor->GetActiveViewport();
    if (!Viewport)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("No active viewport found"));
    }
    
    // Read pixels from viewport
    TArray<FColor> Bitmap;
    FIntPoint ViewportSize = Viewport->GetSizeXY();
    
    // Use requested size or viewport size (whichever is smaller to avoid errors)
    int32 ActualWidth = FMath::Min(Width, ViewportSize.X);
    int32 ActualHeight = FMath::Min(Height, ViewportSize.Y);
    
    if (!Viewport->ReadPixels(Bitmap, FReadSurfaceDataFlags(), FIntRect(0, 0, ActualWidth, ActualHeight)))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to read pixels from viewport"));
    }
    
    // Validate bitmap
    if (Bitmap.Num() == 0)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Captured bitmap is empty"));
    }
    
    // Ensure output directory exists
    FString Directory = FPaths::GetPath(OutputPath);
    if (!FPaths::DirectoryExists(Directory))
    {
        if (!IFileManager::Get().MakeDirectory(*Directory, true))
        {
            return FUmgMcpCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Failed to create output directory: %s"), *Directory)
            );
        }
    }
    
    // Save image based on format
    bool bSuccess = false;
    if (Format.Equals(TEXT("PNG"), ESearchCase::IgnoreCase))
    {
        // PNG format - use FImageUtils for proper PNG encoding
        TArray64<uint8> CompressedData;
        FImageUtils::PNGCompressImageArray(ActualWidth, ActualHeight, Bitmap, CompressedData);
        
        if (CompressedData.Num() > 0)
        {
            bSuccess = FFileHelper::SaveArrayToFile(CompressedData, *OutputPath);
        }
    }
    else if (Format.Equals(TEXT("BMP"), ESearchCase::IgnoreCase))
    {
        // BMP format using CreateBitmap
        // Note: CreateBitmap adds frame number suffix (e.g., "file00000.bmp")
        bSuccess = FFileHelper::CreateBitmap(*OutputPath, ActualWidth, ActualHeight, Bitmap.GetData(), 
                                              nullptr, &IFileManager::Get(), nullptr, false);
    }
    else if (Format.Equals(TEXT("JPG"), ESearchCase::IgnoreCase) || Format.Equals(TEXT("JPEG"), ESearchCase::IgnoreCase))
    {
        // JPG format - use FImageUtils (note: CompressImageArray returns void, not bool)
        // Note: CompressImageArray uses TArray<uint8>, not TArray64
        TArray<uint8> CompressedData;
        FImageUtils::CompressImageArray(ActualWidth, ActualHeight, Bitmap, CompressedData);
        
        // Check if compression produced data
        if (CompressedData.Num() > 0)
        {
            bSuccess = FFileHelper::SaveArrayToFile(CompressedData, *OutputPath);
        }
    }
    else
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Unsupported format: %s. Use PNG, JPG, or BMP"), *Format)
        );
    }
    
    if (!bSuccess)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Failed to save screenshot to: %s"), *OutputPath)
        );
    }
    
    // Return success response with metadata
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), true);
    ResultObj->SetStringField(TEXT("path"), OutputPath);
    ResultObj->SetNumberField(TEXT("width"), ActualWidth);
    ResultObj->SetNumberField(TEXT("height"), ActualHeight);
    ResultObj->SetStringField(TEXT("format"), Format);
    
    int64 FileSize = IFileManager::Get().FileSize(*OutputPath);
    if (FileSize >= 0)
    {
        ResultObj->SetNumberField(TEXT("file_size"), static_cast<double>(FileSize));
    }
    
    UE_LOG(LogTemp, Log, TEXT("Screenshot saved successfully: %s (%dx%d)"), *OutputPath, ActualWidth, ActualHeight);
    
    return ResultObj;
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleTakeUMGScreenshot(const TSharedPtr<FJsonObject>& Params)
{
    // Extract parameters
    FString AssetPath;
    FString OutputPath;
    int32 Width = 1920;
    int32 Height = 1080;
    
    if (!Params->TryGetStringField(TEXT("asset_path"), AssetPath))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'asset_path' parameter"));
    }
    
    if (!Params->TryGetStringField(TEXT("output_path"), OutputPath))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'output_path' parameter"));
    }
    
    // Get width and height as doubles first (JSON number type)
    double TempWidth = 1920.0;
    double TempHeight = 1080.0;
    Params->TryGetNumberField(TEXT("width"), TempWidth);
    Params->TryGetNumberField(TEXT("height"), TempHeight);
    Width = static_cast<int32>(TempWidth);
    Height = static_cast<int32>(TempHeight);
    
    // For now, delegate to regular screenshot with a note
    // Full UMG-specific rendering would require:
    // 1. Loading the UMG asset
    // 2. Creating a render target
    // 3. Drawing the widget to the render target
    // 4. Reading pixels from render target
    // 5. Saving to file
    
    // MVP approach: Use regular screenshot if UMG editor is open
    UE_LOG(LogTemp, Warning, TEXT("take_umg_screenshot: Using viewport screenshot. Ensure UMG asset '%s' is open in editor"), *AssetPath);
    
    // Call regular screenshot handler
    TSharedPtr<FJsonObject> ScreenshotParams = MakeShared<FJsonObject>();
    ScreenshotParams->SetStringField(TEXT("output_path"), OutputPath);
    ScreenshotParams->SetNumberField(TEXT("width"), static_cast<double>(Width));
    ScreenshotParams->SetNumberField(TEXT("height"), static_cast<double>(Height));
    ScreenshotParams->SetStringField(TEXT("format"), TEXT("PNG"));
    
    TSharedPtr<FJsonObject> Result = HandleTakeScreenshot(ScreenshotParams);
    
    // Add note about asset path
    if (Result.IsValid() && Result->HasField(TEXT("success")))
    {
        Result->SetStringField(TEXT("asset_path"), AssetPath);
        Result->SetStringField(TEXT("note"), TEXT("Screenshot taken from active viewport. Ensure UMG asset is open."));
    }
    
    return Result;
}

TSharedPtr<FJsonObject> FUmgMcpEditorCommands::HandleTakeCleanScreenshot(const TSharedPtr<FJsonObject>& Params)
{
    // Extract parameters
    FString AssetPath;
    FString OutputPath;
    int32 Width = 1920;
    int32 Height = 1080;
    FString Format = TEXT("PNG");
    FString BackgroundColorStr = TEXT("transparent");
    
    if (!Params->TryGetStringField(TEXT("asset_path"), AssetPath))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'asset_path' parameter"));
    }
    
    if (!Params->TryGetStringField(TEXT("output_path"), OutputPath))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Missing 'output_path' parameter"));
    }
    
    // Get optional parameters
    double TempWidth = 1920.0;
    double TempHeight = 1080.0;
    Params->TryGetNumberField(TEXT("width"), TempWidth);
    Params->TryGetNumberField(TEXT("height"), TempHeight);
    Width = static_cast<int32>(TempWidth);
    Height = static_cast<int32>(TempHeight);
    
    Params->TryGetStringField(TEXT("format"), Format);
    Params->TryGetStringField(TEXT("background_color"), BackgroundColorStr);
    
    UE_LOG(LogTemp, Display, TEXT("HandleTakeCleanScreenshot: asset_path=%s, output=%s, size=%dx%d"), 
           *AssetPath, *OutputPath, Width, Height);
    
    // Load Widget Blueprint
    UObject* LoadedAsset = LoadObject<UObject>(nullptr, *AssetPath);
    if (!LoadedAsset)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Failed to load asset: %s"), *AssetPath)
        );
    }
    
    // Try to cast to UWidgetBlueprint
    UWidgetBlueprint* WidgetBP = Cast<UWidgetBlueprint>(LoadedAsset);
    if (!WidgetBP)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Asset is not a Widget Blueprint: %s"), *AssetPath)
        );
    }
    
    if (!WidgetBP->GeneratedClass)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Widget Blueprint has no GeneratedClass (not compiled?): %s"), *AssetPath)
        );
    }
    
    // Get World context
    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("No valid World context"));
    }
    
    UE_LOG(LogTemp, Display, TEXT("World context obtained: %s"), *World->GetName());
    
    // Create widget instance (use transient package to avoid conflicts)
    UUserWidget* Widget = NewObject<UUserWidget>(GetTransientPackage(), WidgetBP->GeneratedClass);
    if (!Widget)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to instantiate widget"));
    }
    
    // Initialize the widget
    Widget->Initialize();
    
    UE_LOG(LogTemp, Display, TEXT("Widget instantiated: %s"), *Widget->GetName());
    
    // Create render target
    UTextureRenderTarget2D* RenderTarget = NewObject<UTextureRenderTarget2D>();
    if (!RenderTarget)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to create RenderTarget"));
    }
    
    // Initialize render target
    RenderTarget->InitAutoFormat(Width, Height);
    
    // Parse and set background color
    FLinearColor ClearColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f); // Default: transparent
    if (BackgroundColorStr.Equals(TEXT("white"), ESearchCase::IgnoreCase))
    {
        ClearColor = FLinearColor::White;
    }
    else if (BackgroundColorStr.Equals(TEXT("black"), ESearchCase::IgnoreCase))
    {
        ClearColor = FLinearColor::Black;
    }
    
    RenderTarget->ClearColor = ClearColor;
    RenderTarget->bAutoGenerateMips = false;
    RenderTarget->UpdateResourceImmediate(true);
    
    UE_LOG(LogTemp, Display, TEXT("RenderTarget created: %dx%d, background=%s"), 
           Width, Height, *BackgroundColorStr);
    
    // Draw widget to render target using FWidgetRenderer
    // Must use MakeShared for FWidgetRenderer (requires shared pointer semantics)
    TSharedRef<FWidgetRenderer> WidgetRenderer = MakeShared<FWidgetRenderer>(true, false);
    
    UE_LOG(LogTemp, Display, TEXT("Starting widget rendering..."));
    
    // Draw widget to render target
    // TakeWidget() creates the slate widget tree
    TSharedRef<SWidget> SlateWidget = Widget->TakeWidget();
    FVector2D DrawSize(Width, Height);
    
    WidgetRenderer->DrawWidget(RenderTarget, SlateWidget, DrawSize, 0.0f);
    
    UE_LOG(LogTemp, Display, TEXT("Widget drawn to RenderTarget"));
    
    // Read pixels from render target
    FTextureRenderTargetResource* RTResource = RenderTarget->GameThread_GetRenderTargetResource();
    if (!RTResource)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to get RenderTarget resource"));
    }
    
    TArray<FColor> Bitmap;
    FReadSurfaceDataFlags ReadFlags;
    ReadFlags.SetLinearToGamma(false); // No gamma correction for UI
    
    if (!RTResource->ReadPixels(Bitmap, ReadFlags))
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Failed to read pixels from RenderTarget"));
    }
    
    if (Bitmap.Num() == 0)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(TEXT("Read pixels returned empty array"));
    }
    
    UE_LOG(LogTemp, Display, TEXT("Pixels read from RenderTarget: %d pixels"), Bitmap.Num());
    
    // Ensure output directory exists
    FString Directory = FPaths::GetPath(OutputPath);
    if (!FPaths::DirectoryExists(Directory))
    {
        if (!IFileManager::Get().MakeDirectory(*Directory, true))
        {
            return FUmgMcpCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Failed to create output directory: %s"), *Directory)
            );
        }
    }
    
    // Save image based on format
    bool bSuccess = false;
    if (Format.Equals(TEXT("PNG"), ESearchCase::IgnoreCase))
    {
        TArray64<uint8> CompressedData;
        FImageUtils::PNGCompressImageArray(Width, Height, Bitmap, CompressedData);
        
        if (CompressedData.Num() > 0)
        {
            bSuccess = FFileHelper::SaveArrayToFile(CompressedData, *OutputPath);
        }
    }
    else if (Format.Equals(TEXT("JPG"), ESearchCase::IgnoreCase) || Format.Equals(TEXT("JPEG"), ESearchCase::IgnoreCase))
    {
        TArray<uint8> CompressedData;
        FImageUtils::CompressImageArray(Width, Height, Bitmap, CompressedData);
        
        if (CompressedData.Num() > 0)
        {
            bSuccess = FFileHelper::SaveArrayToFile(CompressedData, *OutputPath);
        }
    }
    else
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Unsupported format: %s. Use PNG or JPG"), *Format)
        );
    }
    
    if (!bSuccess)
    {
        return FUmgMcpCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Failed to save screenshot to: %s"), *OutputPath)
        );
    }
    
    // Return success response
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), true);
    ResultObj->SetStringField(TEXT("path"), OutputPath);
    ResultObj->SetStringField(TEXT("asset_path"), AssetPath);
    ResultObj->SetNumberField(TEXT("width"), Width);
    ResultObj->SetNumberField(TEXT("height"), Height);
    ResultObj->SetStringField(TEXT("format"), Format);
    ResultObj->SetStringField(TEXT("background_color"), BackgroundColorStr);
    ResultObj->SetStringField(TEXT("method"), TEXT("render_target"));
    
    int64 FileSize = IFileManager::Get().FileSize(*OutputPath);
    if (FileSize >= 0)
    {
        ResultObj->SetNumberField(TEXT("file_size"), static_cast<double>(FileSize));
    }
    
    UE_LOG(LogTemp, Log, TEXT("Clean screenshot saved successfully: %s (%dx%d, %s)"), 
           *OutputPath, Width, Height, *Format);
    
    return ResultObj;
}
