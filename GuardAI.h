#pragma once

#include <string>
#include <vector>
#include <cstdint>

//Контроллер ИИ охранника: патрулирование, реакция на тревогу, бой.
//Guard AI Controller: patrolling, alert response, combat.

// Текущее состояние ИИ охранника
// Current AI Guard state
enum class EGuardState : uint8_t {
    Patrolling = 0,      // Спокойное патрулирование
    Investigating = 1,   // Движение на звук тревоги / стрельбы | Moving toward an alert or gunshot sound
    Combat = 2           // Активный бой 
};

// Доступные маршруты патрулирования (выбираются рандомно)
// Available patrol routes (selected randomly on initialization)
enum class EPatrolRoute : uint8_t {
    None = 0,
    PerimeterWall = 1,   // Обход внешнего периметра 
    MainGate = 2,        // Пост у главных ворот
    WarehouseZone = 3,   // Складская зона
    AdminBuilding = 4    // Административный корпус
};

// Доступные боевые действия охранника (выбираются автоматически в зависимости от инвентаря)
// Available guard combat actions (selected automatically based on inventory)
enum class ECombatAction : uint8_t {
    None = 0,            // Вне боя | Out of combat
    PistolAttack = 1,    // Стрельба из пистолета (при наличии в инвентаре) | Ranged pistol fire (if equipped)
    FlashlightBlind = 2  // Ослепление фонариком | Blinding target with flashlight
};


// Типы предметов в инвентаре охранника
enum class EGuardItemType : uint8_t {
    Flashlight = 0,      // Обязательный предмет (есть у 100% охранников) | Mandatory item (present on 100% of guards)
    Pistol = 1,          // Огнестрельное оружие (опционально) | Firearm (optional)
    Donut = 2            // Восстанавливает выносливость вне боя (опционально) | Restores stamina outside of combat (optional)
};

// Слот инвентаря
struct FInventorySlot {
    EGuardItemType ItemType = EGuardItemType::Flashlight;       // Тип предмета в слоте
    int32_t Quantity = 0;                                       // Количество единиц предмета | Item stack quantity
    int32_t Ammo = 0;                                           // Текущий боезапас пистолет | Current ammo count for Pistol
    bool bIsEquipped = false;                                   // Экипирован ли предмет в данный момент | Whether the item is currently equipped
};

// Конфигурация восприятия и поведения охранника
// Guard perception and behavior configuration
struct FGuardConfig {
    uint32_t GuardId = 0;                                   // Уникальный ID охранника | Unique guard ID
    EPatrolRoute AssignedRoute = EPatrolRoute::None;        // Назначенный маршрут патрулирования | Assigned patrol route
    std::vector<EPatrolRoute> AllowedRoutes;                // Доступные маршруты для архетипа (из YAML) | Allowed patrol routes for the archetype (from YAML)
    float SightRadius = 1500.0f;          // Радиус визуального обнаружения (см) | Visual detection radius (cm)
    float ShoutAlertRadius = 2500.0f;     // Радиус слышимости крика "Враг!" (см) | Hearing radius for the "Enemy!" shout (cm)
    float CombatSoundRadius = 4000.0f;    // Радиус слышимости звуков боя (см) | Hearing radius for combat sounds (cm)
    std::vector<FInventorySlot> Inventory;
};

class GuardAIController {
public:
    void Initialize(const FGuardConfig& Config);
    void Tick(float DeltaTime);

    // События восприятия
    void OnEnemySpotted(uint64_t EnemyId, float X, float Y, float Z);
    void OnAlertSoundHeard(const std::string& SoundTag, float SourceX, float SourceY, float SourceZ);

private:
    EGuardState CurrentState = EGuardState::Patrolling;
    ECombatAction CurrentCombatAction = ECombatAction::None;
    uint64_t CurrentTargetId = 0;                   // ID текущей цели в бою (0 — цель отсутствует) | Current combat target ID (0 if none)
    FGuardConfig ActiveConfig;

    void SelectRandomPatrolRoute();
    void BroadcastShout(const std::string& Phrase); // Крик "Враг!" для соседних юнитов | Shouts "Enemy!" to alert nearby units
    void ExecuteCombatAction(uint64_t TargetId);    // Стрельба из пистолета ИЛИ ослепление фонариком | Fires pistol OR blinds target with flashlight
    bool HasItem(EGuardItemType Type) const;    // Есть ли предмет заданного типа
};
