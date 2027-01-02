#pragma once
// MODULAR 1.16.0 : Figer (la source seule, calculee hors temps reel, enregistree en WAV avec sa note),
// Ma table (cycles figes reunis en une table d'onde), presets d'un oscillateur (.anksosc) et de toute la
// source (.ankssrc). Tout se fait hors du calcul du son, sur le fil de l'interface.
// Documents / ANKS Labs / MODULAR (les tests le deplacent avec la variable ANKS_MODULAR_FOLDER).
juce::File ModularProcessor::ankSRoot() {
    const auto custom = juce::SystemStats::getEnvironmentVariable("ANKS_MODULAR_FOLDER", {});
    if (custom.isNotEmpty())
        return juce::File(custom);
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("ANKS Labs")
        .getChildFile("MODULAR");
}
juce::File ModularProcessor::ankSFolder(const juce::String& sub) {
    auto root = ankSRoot();
    auto folder = sub.isEmpty() ? root : root.getChildFile(sub);
    folder.createDirectory();
    return folder;
}
void ModularProcessor::putParameter(const juce::String& id, float v) {
    auto* p = state.getParameter(id);
    if (!p)
        return;
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(v));
    p->endChangeGesture();
}
// Reglages utiles a la source seule : oscillateurs, melange, enveloppe de la note, vie de la source.
void ModularProcessor::fillSourceParameters(anks::Parameters& p) const {
    p.toneSource = zcrEnabled->load() > .5f;
    p.tonePreset = 6 + int(zcrPreset->load());
    p.morphSource = !p.toneSource;
    p.useSample = false;
    p.fm.enabled = false;
    p.noSource = false;
    p.oscMorph = sourcePointers[1]->load();
    p.oscTune = sourcePointers[2]->load();
    p.oscPhase = sourcePointers[3]->load();
    p.attack = state.getRawParameterValue("attack")->load();
    p.release = state.getRawParameterValue("release")->load();
    for (size_t i = 0; i < anks::chassisFieldCount; ++i)
        p.chassis[i] = chassisPointers[i]->load();
    for (size_t slot = 0; slot < 2; ++slot) {
        const auto type = anks::oscTypeOf(p.chassis[slot == 0 ? anks::oa_type : anks::ob_type]);
        if (type != anks::OscType::Historique)
            for (size_t k = 0; k < size_t(anks::oscKnobCount); ++k)
                p.oscKnobs[slot][k] = oscPointers[slot][size_t(type)][k]->load();
    }
    p.userTable = userTable.load();
    // Sans le rack (emplacements vides), sans la vie du rack, sans transposition ni molette.
    p.rack = {};
    p.rack.enabled = true;
    auto& c = p.chassis;
    c[anks::transpose] = 0;
    c[anks::lr_amount] = 0;
    c[anks::lr_pitch] = 0;
    c[anks::mod_wheel] = 0;
}
// Ecrit un WAV 24 bits mono a 48 kHz avec sa note d'origine (et sa boucle si loopEnd > 0).
bool ModularProcessor::writeWave(const juce::File& file, const std::vector<float>& audio, int root,
                                 int loopEnd) const {
    juce::StringPairArray meta;
    meta.set("MidiUnityNote", juce::String(root));
    if (loopEnd > 0) {
        meta.set("NumSampleLoops", "1");
        meta.set("Loop0Start", "0");
        meta.set("Loop0End", juce::String(loopEnd));
        meta.set("Loop0Type", "0");
    }
    file.deleteFile();
    std::unique_ptr<juce::FileOutputStream> out(file.createOutputStream());
    if (!out)
        return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(out.get(), 48000, 1, 24, meta, 0));
    if (!writer)
        return false;
    out.release();
    const float* channels[] = {audio.data()};
    return writer->writeFromFloatArrays(channels, 1, int(audio.size()));
}
// Un cycle de 2048 points s'ajoute a Ma table (16 cycles au plus : le plus ancien part).
juce::String ModularProcessor::appendCycle(const std::vector<float>& cycle) {
    const auto file = ankSFolder(juce::String::fromUTF8("Mes tables")).getChildFile("Ma table.wav");
    std::vector<float> frames;
    if (file.existsAsFile()) {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader(
            wav.createReaderFor(file.createInputStream().release(), true));
        if (reader && reader->lengthInSamples >= 2048 && reader->lengthInSamples <= 2048 * 16) {
            juce::AudioBuffer<float> buffer(1, int(reader->lengthInSamples));
            reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, false);
            const int whole = buffer.getNumSamples() / 2048 * 2048;
            frames.assign(buffer.getReadPointer(0), buffer.getReadPointer(0) + whole);
        }
    }
    frames.insert(frames.end(), cycle.begin(), cycle.end());
    if (frames.size() > size_t(2048 * 16))
        frames.erase(frames.begin(), frames.begin() + long(frames.size() - size_t(2048 * 16)));
    if (!writeWave(file, frames, 60, 0))
        return juce::String::fromUTF8("Ma table : écriture impossible.");
    reloadUserTable();
    return juce::String::fromUTF8("Cycle ajouté à Ma table (") + juce::String(int(frames.size() / 2048)) +
           " / 16).";
}
// Relit Ma table et la publie pour le calcul du son sans verrou.
void ModularProcessor::reloadUserTable() {
    const auto file =
        ankSRoot().getChildFile(juce::String::fromUTF8("Mes tables")).getChildFile("Ma table.wav");
    if (!file.existsAsFile())
        return;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> reader(
        wav.createReaderFor(file.createInputStream().release(), true));
    if (!reader || reader->lengthInSamples < 2048 || reader->lengthInSamples > 2048 * 16)
        return;
    juce::AudioBuffer<float> buffer(1, int(reader->lengthInSamples));
    reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, false);
    const int count = buffer.getNumSamples() / 2048;
    auto bank = std::make_unique<anks::osc::WaveBank>();
    bank->allocate(1, count);
    std::vector<double> cycle(2048);
    for (int f = 0; f < count; ++f) {
        for (int i = 0; i < 2048; ++i)
            cycle[size_t(i)] = buffer.getSample(0, f * 2048 + i);
        bank->setFrame(0, f, cycle);
    }
    userTable.store(bank.get());
    std::rotate(userTableKeep.rbegin(), userTableKeep.rbegin() + 1, userTableKeep.rend());
    userTableKeep[0] = std::move(bank);
}
// Figer : note (avec sa queue), boucle (un nombre entier de cycles, raccord fondu) ou cycle unique.
juce::String ModularProcessor::freezeSource(bool load) {
    auto engine2 = std::make_unique<anks::Engine>();
    fillSourceParameters(engine2->parameters);
    std::unique_ptr<ToneBank> native;
    if (engine2->parameters.toneSource) {
        native = std::make_unique<ToneBank>();
        native->prepare(48000);
        engine2->setVoiceSources(native->pointers());
    }
    const auto c = engine2->parameters.chassis;
    const int mode = juce::jlimit(0, 2, juce::roundToInt(c[anks::fz_mode]));
    const int note = juce::jlimit(24, 96, juce::roundToInt(c[anks::fz_note]));
    const double length = juce::jlimit(.5, 8., c[anks::fz_length]);
    const double rate = 48000, period = rate / anks::midiHz(note);
    // 1.18.0 : une boucle ou un cycle se referme sur lui-meme, la vie du moteur n'y a pas sa place.
    if (mode != 0)
        engine2->parameters.chassis[anks::life_engine] = 0;
    engine2->prepare(rate);
    const int held = mode == 2 ? int(rate * .5) : int(rate * length) + int(rate * (mode == 1 ? .5 : .25));
    const int total = mode == 0 ? held + int(rate * 4) : held;
    std::vector<float> audio(static_cast<size_t>(total));
    for (int n = 0; n < total; ++n) {
        if (n % 128 == 0)
            engine2->beginBlock();
        if (n == 0)
            engine2->noteOn(note, 1, 1);
        if (n == held && mode == 0)
            engine2->noteOff(note, 1);
        audio[size_t(n)] = float(engine2->next());
    }
    const auto typeName = juce::String::fromUTF8(anks::oscInfo(anks::oscTypeOf(c[anks::oa_type])).name);
    const auto stamp = juce::Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S");
    if (mode == 2) {
        std::vector<float> cycle(2048);
        const double start = std::round(rate * .4 / period) * period;
        for (size_t i = 0; i < cycle.size(); ++i) {
            const double x = start + period * double(i) / 2048;
            const size_t j = size_t(x);
            const double t = x - double(j);
            cycle[i] = float(audio[j] + t * (audio[j + 1] - audio[j]));
        }
        const auto file = ankSFolder(juce::String::fromUTF8("Sources figées"))
                              .getChildFile(typeName.replace("'", " ") + " cycle " + stamp + ".wav");
        writeWave(file, cycle, 60, 0);
        lastFreeze = appendCycle(cycle);
        if (load) {
            putParameter("oa_type", float(int(anks::OscType::TableOnde)));
            putParameter(oscKnobId(0, anks::OscType::TableOnde, 0), 13);
            putParameter(oscKnobId(0, anks::OscType::TableOnde, 1), 1);
            putParameter("osc_layout", 1);
            lastFreeze += juce::String::fromUTF8(" A joue Ma table.");
        }
        return lastFreeze;
    }
    int loopEnd = 0;
    if (mode == 1) {
        // Un nombre entier de cycles pris dans la partie tenue. Les 10 premieres ms sont fondues avec ce qui
        // suit la fin de la boucle : en rebouclant, la lecture continue sans saut.
        const int start = int(rate * .25);
        const int cycles = std::max(1, int(length / (period / rate)));
        const int span = std::min(total - start - int(rate * .02), int(std::round(cycles * period)));
        std::vector<float> loop(audio.begin() + start, audio.begin() + start + span);
        const int fade = std::min(int(rate * .01), span / 4);
        for (int i = 0; i < fade; ++i) {
            const float w = float(i) / float(fade);
            loop[size_t(i)] = loop[size_t(i)] * w + audio[size_t(start + span + i)] * (1 - w);
        }
        audio = std::move(loop);
        loopEnd = int(audio.size()) - 1;
    } else {
        // Note : on retire le silence de la fin.
        size_t last = audio.size();
        while (last > 1 && std::abs(audio[last - 1]) < 1e-5f)
            --last;
        audio.resize(std::max<size_t>(last, 64));
    }
    const char* kinds[] = {" note ", " boucle "};
    const auto file = ankSFolder(juce::String::fromUTF8("Sources figées"))
                          .getChildFile(typeName.replace("'", " ") + kinds[mode] + stamp + ".wav");
    if (!writeWave(file, audio, note, loopEnd))
        return lastFreeze = juce::String::fromUTF8("Figer : écriture impossible.");
    lastFreeze = juce::String::fromUTF8("Figé : ") + file.getFileName();
    if (load) {
        auto error = loadSample(file);
        if (error.isNotEmpty())
            return lastFreeze = error;
        putParameter("loop", mode == 1 ? 1.f : 0.f);
        lastFreeze += juce::String::fromUTF8(" (charge en wave)");
    }
    return lastFreeze;
}
// Reglages d'un oscillateur : type, page Base, page Forme (ou forme et largeur du type Historique).
// Le niveau n'en fait pas partie : il appartient au melange (il est garde dans le preset de source).
static const char* const baseIdsA[] = {"oa_octave", "osc_tune", "oa_start",  "oa_fine",
                                       "osc_phase", "oa_track", "osc_morph", "oa_width"};
static const char* const baseIdsB[] = {"ob_octave", "ob_tune",  "ob_start", "ob_fine",
                                       "ob_phase",  "ob_track", "ob_morph", "ob_width"};
static const char* const baseKeys[] = {"octave", "tune", "start", "fine", "phase", "track", "morph", "width"};
juce::ValueTree ModularProcessor::oscillatorTree(int slot) const {
    juce::ValueTree t("ANKSOSC");
    t.setProperty("version", 1, nullptr);
    const auto type = anks::oscTypeOf(chassisPointers[slot == 0 ? anks::oa_type : anks::ob_type]->load());
    t.setProperty("type", int(type), nullptr);
    const auto* ids = slot == 0 ? baseIdsA : baseIdsB;
    for (int i = 0; i < 8; ++i)
        t.setProperty(baseKeys[i], state.getRawParameterValue(ids[i])->load(), nullptr);
    if (type != anks::OscType::Historique)
        for (int k = 0; k < anks::oscKnobCount; ++k)
            t.setProperty("k" + juce::String(k + 1),
                          oscPointers[size_t(slot)][size_t(type)][size_t(k)]->load(), nullptr);
    return t;
}
void ModularProcessor::applyOscillatorTree(const juce::ValueTree& t, int slot) {
    const int type = juce::jlimit(0, anks::oscTypeCount - 1, int(t.getProperty("type", 0)));
    putParameter(slot == 0 ? "oa_type" : "ob_type", float(type));
    const auto* ids = slot == 0 ? baseIdsA : baseIdsB;
    for (int i = 0; i < 8; ++i)
        if (t.hasProperty(baseKeys[i]))
            putParameter(ids[i], float(t.getProperty(baseKeys[i])));
    if (type != 0)
        for (int k = 0; k < anks::oscKnobCount; ++k)
            if (t.hasProperty("k" + juce::String(k + 1)))
                putParameter(oscKnobId(slot, anks::OscType(type), k),
                             float(t.getProperty("k" + juce::String(k + 1))));
    putParameter("osc_layout", 1);
}
static bool writeTree(const juce::File& file, const juce::ValueTree& t) {
    auto xml = t.createXml();
    return xml && xml->writeTo(file);
}
static juce::ValueTree readTree(const juce::File& file, const char* tag) {
    if (file.getSize() > 1024 * 1024)
        return {};
    auto xml = juce::XmlDocument::parse(file);
    if (!xml || !xml->hasTagName(tag))
        return {};
    return juce::ValueTree::fromXml(*xml);
}
juce::File ModularProcessor::saveOscillator(int slot) {
    const auto t = oscillatorTree(slot);
    const auto name = juce::String::fromUTF8(anks::oscInfo(anks::OscType(int(t.getProperty("type")))).name);
    const auto file =
        ankSFolder("Oscillateurs")
            .getChildFile(name.replace("'", " ") + " " +
                          juce::Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S") + ".anksosc");
    return writeTree(file, t) ? file : juce::File{};
}
bool ModularProcessor::loadOscillator(const juce::File& file, int slot) {
    const auto t = readTree(file, "ANKSOSC");
    if (!t.isValid())
        return false;
    applyOscillatorTree(t, slot);
    return true;
}
// Toute la source : les deux oscillateurs et la page Melange (bruit, sous-oscillateur, liens entre A et B).
static const char* const mixIds[] = {
    "noise_level", "noise_color", "sub_level", "sub_shape", "sub_octave",   "sub_follow",  "sync_amount",
    "fm_amount",   "ring_level",  "pm_source", "pm_dest",   "pm_amount",    "menv_attack", "menv_decay",
    "b_lfo",       "b_lfo_rate",  "osc_thick", "glide",     "glide_target", "oa_level",    "ob_level"};
juce::File ModularProcessor::saveSource() {
    juce::ValueTree t("ANKSSRC");
    t.setProperty("version", 1, nullptr);
    auto a = oscillatorTree(0), b = oscillatorTree(1);
    a.setProperty("slot", "A", nullptr);
    b.setProperty("slot", "B", nullptr);
    t.addChild(a, -1, nullptr);
    t.addChild(b, -1, nullptr);
    for (const auto* id : mixIds)
        t.setProperty(id, state.getRawParameterValue(id)->load(), nullptr);
    const auto file = ankSFolder("Sources").getChildFile(
        "Source " + juce::Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S") + ".ankssrc");
    return writeTree(file, t) ? file : juce::File{};
}
bool ModularProcessor::loadSource(const juce::File& file) {
    const auto t = readTree(file, "ANKSSRC");
    if (!t.isValid() || t.getNumChildren() < 2)
        return false;
    applyOscillatorTree(t.getChild(0), 0);
    applyOscillatorTree(t.getChild(1), 1);
    for (const auto* id : mixIds)
        if (t.hasProperty(id))
            putParameter(id, float(t.getProperty(id)));
    chooseOscillatorSource();
    return true;
}
