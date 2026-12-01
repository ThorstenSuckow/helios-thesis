#include <benchmark/benchmark.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include <os/log.h>
#include <os/signpost.h>

constexpr std::int64_t ITERATIONS = 10;
constexpr int REPETITIONS = 10;

static os_log_t SIGNPOST_LOG = os_log_create("helios.benchmark", "scan");

struct Vec3 {
    float x; float y; float z;
};

struct Position {
    Vec3 value;
};

struct Velocity {
    Vec3 value;
};

struct Transform {
    std::array<float, 16> matrix;
};

struct Health {
    float current;
    float maximum;
};

struct Material {
    std::uint32_t albedo;
    std::uint32_t normal;
    float roughness;
    float metallic;
};

// 1. OOP/Laufzeit-Polymorphie
class GameObject {
public:
    virtual ~GameObject() = default;

    GameObject(const Position position,
               const Transform transform,
               const Health health,
               const Material material)
        : position{position},
          transform{transform},
          health{health},
          material{material} {}

    [[nodiscard]] virtual float velocityX() const = 0;

    Position position;
    Transform transform;
    Health health;
    Material material;
};

class SpaceShip final : public GameObject {
public:
    SpaceShip(const Position position,
              const Transform transform,
              const Health health,
              const Material material,
              const Velocity velocity)
        : GameObject{position, transform, health, material},
          velocity{velocity} {}

    [[nodiscard]] float velocityX() const override {
        return velocity.value.x;
    }

    Velocity velocity;
};

using PolymorphicData = std::vector<std::unique_ptr<GameObject>>;

PolymorphicData makePolymorphicData(const std::size_t count) {
    PolymorphicData data;
    data.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = static_cast<float>(i);
        data.push_back(std::make_unique<SpaceShip>(
                Position{{value, value, value}},
                Transform{},
                Health{value, value},
                Material{0, 0, value, value},
                Velocity{{value, value, value}}
        ));
    }
    return data;
}

[[clang::noinline]] double scanPolymorphic(const PolymorphicData& data) {
    double sum = 0.0;
    for (const auto& object : data) {
        sum += object->velocityX();
    }
    return sum;
}

// 2. AoS
struct AOSObject {
    Position position;
    Velocity velocity;
    Transform transform;
    Health health;
    Material material;
};

using AOSData = std::vector<AOSObject>;

AOSData makeAoSData(const std::size_t count) {
    AOSData data;
    data.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = static_cast<float>(i);
        data.push_back({
            Position{{value, value, value}},
            Velocity{{value, value, value}},
            Transform{},
            Health{value, value},
            Material{0, 0, value, value}
        });
    }
    return data;
}

[[clang::noinline]] double scanAoS(const AOSData& data) {
    double sum = 0.0;
    for (const auto& object : data) {
        sum += object.velocity.value.x;
    }
    return sum;
}

// 3. SoA
struct SOAData {
    std::vector<Position> positions;
    std::vector<Velocity> velocities;
    std::vector<Transform> transforms;
    std::vector<Health> healths;
    std::vector<Material> materials;
};

SOAData makeSOAData(const std::size_t count) {
    SOAData data;
    data.positions.reserve(count);
    data.velocities.reserve(count);
    data.transforms.reserve(count);
    data.healths.reserve(count);
    data.materials.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        const auto value = static_cast<float>(i);
        data.positions.push_back(Position{{value, value, value}});
        data.velocities.push_back(Velocity{{value, value, value}});
        data.transforms.push_back(Transform{});
        data.healths.push_back(Health{value, value});
        data.materials.push_back(Material{0, 0, value, value});
    }
    return data;
}

[[clang::noinline]] double scanSOA(const SOAData& data) {
    double sum = 0.0;
    for (const auto& velocity : data.velocities) {
        sum += velocity.value.x;
    }
    return sum;
}

// Benchmarks
static void BM_Polymorphic(benchmark::State& state) {
    const auto count = static_cast<std::size_t>(state.range(0));
    const auto data = makePolymorphicData(count);
    benchmark::ClobberMemory();
    auto warmup = scanPolymorphic(data);
    benchmark::DoNotOptimize(warmup);

    const auto signpostId = os_signpost_id_generate(SIGNPOST_LOG);

    os_signpost_interval_begin(
        SIGNPOST_LOG, signpostId, "BM_Polymorphic_Measurement",
        "count=%zu", count);

    for (auto _ : state) {
        auto sum = scanPolymorphic(data);
        benchmark::DoNotOptimize(sum);
    }

    os_signpost_interval_end(
        SIGNPOST_LOG, signpostId, "BM_Polymorphic_Measurement",
        "count=%zu", count);

    state.SetItemsProcessed(
        static_cast<std::int64_t>(state.iterations() * count));
}

static void BM_AOS(benchmark::State& state) {
    const auto count = static_cast<std::size_t>(state.range(0));
    const auto data = makeAoSData(count);
    benchmark::ClobberMemory();
    auto warmup = scanAoS(data);
    benchmark::DoNotOptimize(warmup);

    const auto signpostId = os_signpost_id_generate(SIGNPOST_LOG);

    os_signpost_interval_begin(
        SIGNPOST_LOG, signpostId, "BM_AOS_Measurement",
        "count=%zu", count);

    for (auto _ : state) {
        auto sum = scanAoS(data);
        benchmark::DoNotOptimize(sum);
    }

    os_signpost_interval_end(
        SIGNPOST_LOG, signpostId, "BM_AOS_Measurement",
        "count=%zu", count);

    state.SetItemsProcessed(
        static_cast<std::int64_t>(state.iterations() * count));
}

static void BM_SOA(benchmark::State& state) {
    const auto count = static_cast<std::size_t>(state.range(0));
    const auto data = makeSOAData(count);
    benchmark::ClobberMemory();
    auto warmup = scanSOA(data);
    benchmark::DoNotOptimize(warmup);

    const auto signpostId = os_signpost_id_generate(SIGNPOST_LOG);

    os_signpost_interval_begin(
        SIGNPOST_LOG, signpostId, "BM_SOA_Measurement",
        "count=%zu", count);

    for (auto _ : state) {
        auto sum = scanSOA(data);
        benchmark::DoNotOptimize(sum);
    }

    os_signpost_interval_end(
        SIGNPOST_LOG, signpostId, "BM_SOA_Measurement",
        "count=%zu", count);

    state.SetItemsProcessed(
        static_cast<std::int64_t>(state.iterations() * count));
}

static void configure(benchmark::internal::Benchmark* benchmark) {
    benchmark
        ->Arg(10'000)
        ->Arg(500'000)
        ->Arg(5'000'000)
        ->Iterations(ITERATIONS)
        ->Repetitions(REPETITIONS)
        ->ReportAggregatesOnly(true);
}

BENCHMARK(BM_Polymorphic)->Apply(configure);
BENCHMARK(BM_AOS)->Apply(configure);
BENCHMARK(BM_SOA)->Apply(configure);

BENCHMARK_MAIN();