#include "FactoryBank.h"
#include "PerformanceCore.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
void word(std::ostream& out, uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i)
        out.put(char((value >> (8 * i)) & 255));
}
void writeWave(const std::filesystem::path& file, const std::vector<int16_t>& data) {
    std::ofstream out(file, std::ios::binary);
    out.write("RIFF", 4);
    word(out, 36 + uint32_t(data.size() * 2), 4);
    out.write("WAVEfmt ", 8);
    word(out, 16, 4);
    word(out, 1, 2);
    word(out, 1, 2);
    word(out, 48000, 4);
    word(out, 96000, 4);
    word(out, 2, 2);
    word(out, 16, 2);
    out.write("data", 4);
    word(out, uint32_t(data.size() * 2), 4);
    for (auto sample : data)
        word(out, uint16_t(sample), 2);
}
int fieldIndex(const std::string& id) {
    for (const auto& field : anks::rackFields)
        if (id == field.id)
            return anks::performance::index(&field);
    for (const auto& field : anks::lightFields)
        if (id == field.id)
            return anks::performance::index(&field);
    for (const auto& field : anks::lifeFields)
        if (id == field.id)
            return anks::performance::index(&field);
    return -1;
}
void validate(const anks::factory::Patch& patch) {
    require(patch.gestures.size() == 8, "expected eight meaningful gestures");
    require(patch.low < patch.high, "invalid suggested register");
    require(patch.sound.morphSource && !patch.sound.useSample, "factory needs an external sample");
    std::set<std::pair<int, std::string>> routes;
    for (const auto& g : patch.gestures) {
        require(g.low < g.high, "empty macro range");
        auto module = patch.sound.rack.modules[size_t(g.module)];
        require(anks::performance::target(module, fieldIndex(g.field)).field != nullptr,
                "macro points to an inactive control");
        require(routes.insert({g.module, g.field}).second, "duplicate macro target");
    }
    for (const auto& module : patch.sound.rack.modules)
        require(!anks::isSurge(module.type) && module.type != anks::Module::FxRack,
                "atelier patch depends on third-party effects");
}
void render(anks::Engine& engine, const anks::factory::Patch& patch, int index,
            const std::filesystem::path& directory, std::ostream& report) {
    engine.panic();
    engine.parameters = patch.sound;
    std::vector<int16_t> audio;
    double peak = 0, energy = 0;
    size_t clipped = 0;
    constexpr int frames = 48000 * 4;
    for (int i = 0; i < frames; ++i) {
        if (i % 128 == 0)
            engine.beginBlock();
        for (int note = 0; note < 3; ++note) {
            const int pitch = note == 0 ? patch.low : note == 1 ? (patch.low + patch.high) / 2 : patch.high;
            if (i == note * 36000)
                engine.noteOn(pitch, 1, .7 + note * .1);
            if (i == note * 36000 + 28000)
                engine.noteOff(pitch, 1);
        }
        const auto frame = engine.nextStereo();
        const double value = (frame.left + frame.right) * .5;
        require(std::isfinite(value), "non-finite factory audio");
        peak = std::max(peak, std::abs(value));
        energy += value * value;
        clipped += std::abs(value) >= .999;
        if (!directory.empty())
            audio.push_back(int16_t(std::clamp(value, -1., 1.) * 32767));
    }
    require(energy / frames > 1e-8, "silent factory patch");
    require(clipped < frames / 100, "factory patch clips persistently");
    report << index + 1 << ';' << patch.name << ';' << peak << ';' << std::sqrt(energy / frames)
           << ';' << clipped << '\n';
    if (!directory.empty())
        writeWave(directory / (std::to_string(index + 1) + ".wav"), audio);
}
}
int main(int argc, char** argv) {
    try {
        const std::filesystem::path output = argc > 1 ? argv[1] : "";
        if (!output.empty())
            std::filesystem::create_directories(output);
        std::ofstream csv(output.empty() ? "factory-validation.csv" : output / "factory-validation.csv");
        csv << "Numero;Nom;Crete;RMS;Echantillons plafond\n";
        const auto& bank = anks::factory::bank();
        require(bank.size() == 30, "factory bank must have thirty sounds");
        auto engine = std::make_unique<anks::Engine>();
        engine->prepare(48000);
        std::set<std::string> names;
        for (size_t i = 0; i < bank.size(); ++i) {
            std::cout << "Checking " << bank[i].name << std::endl;
            require(names.insert(bank[i].name).second, "duplicate patch name");
            validate(bank[i]);
            render(*engine, bank[i], int(i), output, csv);
        }
        std::cout << "PASS factory bank: 30 distinct patches, eight routes, finite audible renders\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL factory bank: " << e.what() << '\n';
        return 1;
    }
}
