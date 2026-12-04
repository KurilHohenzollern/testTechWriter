#pragma once

#include <string>
#include <vector>
#include <cstdint>

// Доступные маршруты патрулирования (выбираются рандомно)
enum class EPatrolRoute : uint8_t {
    None = 0,
    PerimeterWall = 1,   // Обход внешнего периметра
    MainGate = 2,        // Пост у главных ворот
    WarehouseZone = 3,   // Складская зона
    AdminBuilding = 4    // Административный корпус
};

// Текущее состояние ИИ охранника
enum class EGuardState : uint8_t {
    Patrolling = 0,      // Спокойное патрулирование
    Investigating = 1,   // Движение на звук тревоги / стрельбы
    Combat = 2           // Активный бой / преследование цели
};

// Типы предметов в инвентаре охранника
enum class EGuardItemType : uint8_t {
    Flashlight = 0,      // Обязательный предмет (есть у 100% охранников)
    Pistol = 1,          // Огнестрельное оружие (опционально)
    Donut = 2            // Восстанавливает выносливость вне боя (опционально)
};

// Слот инвентаря
struct FInventorySlot {
    EGuardItemType ItemType;
    int32_t Quantity;
    bool bIsEquipped;
};

// Конфигурация восприятия и поведения охранника
struct FGuardConfig {
    uint32_t GuardId;
    EPatrolRoute AssignedRoute;
    float SightRadius = 1500.0f;          // Радиус визуального обнаружения (см)
    float ShoutAlertRadius = 2500.0f;     // Радиус слышимости крика "Враг!" (см)
    float CombatSoundRadius = 4000.0f;    // Радиус слышимости звуков боя (см)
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
    FGuardConfig ActiveConfig;

    void SelectRandomPatrolRoute();
    void BroadcastShout(const std::string& Phrase); // Крик "Враг!" для соседних юнитов
    void ExecuteCombatAction(uint64_t TargetId);    // Стрельба из пистолета ИЛИ ослепление фонариком
    bool HasItem(EGuardItemType Type) const;    // Есть ли предмет заданного типа
};
