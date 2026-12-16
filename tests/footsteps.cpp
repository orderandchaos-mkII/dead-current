#include "foley.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using namespace dc::foley;
#define CHECK(e)                                                                                       \
    do {                                                                                               \
        if (!(e)) throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " #e); \
    } while (0)

namespace {
struct Meter {
    double energy = 0, moment = 0, edges = 0, tail = 0, onset = 0;
    void add(const vector<float> &samples) {
        CHECK(!samples.empty() && samples.front() == 0 && samples.back() == 0);
        double previous = 0, sum = 0, total = 0;
        for (size_t i = 0; i < samples.size(); ++i) {
            const double x = samples[i];
            CHECK(std::isfinite(x) && std::abs(x) < .93);
            total += x * x;
            moment += i * x * x;
            edges += (x - previous) * (x - previous);
            if (i < rate * .035) onset += x * x;
            if (i > rate * .129) tail += x * x;
            previous = x;
            sum += x;
        }
        CHECK(std::abs(sum / samples.size()) < .004 && total / samples.size() > .00001);
        energy += total;
    }
};

// Look for periodicity in the first contact. A damped plate should produce
// a short pitched rattle, while a hollow plank keeps ringing.
double resonance(const vector<float> &surface) {
    constexpr int length = rate * 58 / 1000;
    double best = 0, energy = 0;
    for (int i = 0; i < length; ++i) energy += surface[i] * surface[i];
    for (int lag = rate * 3 / 1000; lag <= rate * 12 / 1000; lag += 4) {
        double value = 0;
        for (int i = lag; i < length; ++i) value += surface[i - lag] * surface[i];
        best = std::max(best, std::abs(value));
    }
    return best / energy;
}

void bank() {
    std::array<Meter, Timber + 1> steps{};
    std::array<double, Timber + 1> ring{};
    size_t bytes = 0;
    for (int floor = Road; floor <= Timber; ++floor) {
        Meter movement[5]{};
        for (int gait = 0; gait < 5; ++gait) {
            std::array<vector<float>, takes> variations;
            for (int take = 0; take < takes; ++take) {
                const auto layers = footstep(Floor(floor), gait, take);
                const auto n = layers[0].size();
                CHECK(n > rate / 5 && n < rate * .7);
                for (const auto &layer : layers) {
                    CHECK(layer.size() == n);
                    Meter{}.add(layer);
                }
                if (!gait) {
                    steps[floor].add(layers[1]);
                    ring[floor] += resonance(layers[1]) / takes;
                }
                // A re-export must use the same dry takes as the game.
                if (!take) CHECK(layers == footstep(Floor(floor), gait, take));
                auto &mix = variations[take];
                mix.resize(n);
                for (size_t i = 0; i < n; ++i) mix[i] = layers[0][i] + layers[1][i] + layers[2][i];
                movement[gait].add(mix);
                bytes += n * sizeof(float);
                for (int other = 0; other < take; ++other) {
                    const auto &prior = variations[other];
                    double dot = 0, a = 0, b = 0;
                    for (size_t i = 0; i < std::min(prior.size(), n); ++i) {
                        a += mix[i] * mix[i];
                        b += prior[i] * prior[i];
                        dot += prior[i] * mix[i];
                    }
                    CHECK(std::abs(dot) < .8 * std::sqrt(a * b));
                }
            }
        }
        const auto &[walk, quiet, sprint, crawl, land] = movement;
        CHECK(quiet.energy < walk.energy && crawl.energy < walk.energy);
        CHECK(land.energy > sprint.energy && sprint.energy > walk.energy);
        CHECK(crawl.moment / crawl.energy > 1.45 * sprint.moment / sprint.energy);
    }
    auto brightness = [&](int floor) { return steps[floor].edges / steps[floor].energy; };
    CHECK(brightness(Road) > 1.5 * brightness(Earth));
    CHECK(brightness(Metal) > 2 * brightness(Timber));
    CHECK(ring[Metal] > 1.5 * ring[Earth] && ring[Timber] > 1.5 * ring[Road]);
    CHECK(ring[Metal] < .85 * ring[Timber]);
    // Keep the early thud from swallowing the pressure and release.
    for (int floor : {Road, Metal, Earth}) {
        CHECK(steps[floor].onset < .54 * steps[floor].energy);
        CHECK(steps[floor].tail > .14 * steps[floor].energy);
    }
    // A shoe coming off loose earth carries a few delayed stick and grit
    // impacts. Asphalt should already be falling back to a quiet scrape.
    CHECK(steps[Earth].tail / steps[Earth].energy > 1.35 * steps[Road].tail / steps[Road].energy);
    CHECK(steps[Waterway].tail / steps[Waterway].energy > 2 * steps[Road].tail / steps[Road].energy);
    CHECK(bytes < 10 * 1024 * 1024);
    std::cout << (Timber + 1) * 5 * takes << " footfalls checked, " << bytes << " bytes mixed\n";
}
} // namespace

int main() {
    try {
        bank();
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
