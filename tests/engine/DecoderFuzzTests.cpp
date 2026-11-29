// P8-04: the decoders and the tag reader against corrupt files - truncated, bytes flipped in the header and the
// body, impossible sizes, the wrong extension, garbage, a float WAV full of NaN / infinity. Every file must decode
// to finite audio or be refused with an error: no crash, no exception, no hang, no NaN reaching a deck.

#include "TestData.h"
#include "engine/TrackDecoder.h"
#include "library/TagReader.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <limits>
#include <random>

using namespace devildj;

namespace
{
juce::MemoryBlock readAll(const juce::File& f)
{
    juce::MemoryBlock m;
    f.loadFileAsData(m);
    return m;
}

struct Mutation
{
    juce::String name, extension;
    juce::MemoryBlock data;
};

std::vector<Mutation> mutationsOf(const juce::File& source, std::mt19937& random)
{
    const auto original = readAll(source);
    const auto size = original.getSize();
    const auto ext = source.getFileExtension();
    std::vector<Mutation> out;
    const auto bytes = [](juce::MemoryBlock& m) { return static_cast<std::uint8_t*>(m.getData()); };

    // Truncated.
    for (const std::size_t at : {std::size_t{0}, std::size_t{1}, std::size_t{12}, std::size_t{44}, std::size_t{100}, size / 3,
                                 size - 1})
        if (at < size)
            out.push_back({"truncated at " + juce::String(static_cast<juce::int64>(at)), ext, juce::MemoryBlock(original.getData(), at)});
    // Bytes flipped in the header (the first 128).
    for (int i = 0; i < 24; ++i)
    {
        Mutation m{"header flip " + juce::String(i), ext, original};
        for (int k = 0; k < 1 + i % 4; ++k)
            bytes(m.data)[random() % std::min<std::size_t>(128, size)] ^= static_cast<std::uint8_t>(1 + random() % 255);
        out.push_back(std::move(m));
    }
    // Blocks of the body overwritten with noise.
    for (int i = 0; i < 8; ++i)
    {
        Mutation m{"body noise " + juce::String(i), ext, original};
        for (int k = 0; k < 16; ++k)
        {
            const auto at = 128 + random() % std::max<std::size_t>(1, size - 192);
            for (std::size_t j = 0; j < 64 && at + j < size; ++j)
                bytes(m.data)[at + j] = static_cast<std::uint8_t>(random());
        }
        out.push_back(std::move(m));
    }
    // Impossible sizes: every 4-byte field in the first 64 bytes set to 0xFFFFFFFF, one at a time.
    for (std::size_t at = 4; at + 4 <= std::min<std::size_t>(64, size); at += 4)
    {
        Mutation m{"size field at " + juce::String(static_cast<juce::int64>(at)), ext, original};
        std::fill_n(bytes(m.data) + at, 4, std::uint8_t{0xff});
        out.push_back(std::move(m));
    }
    // The right bytes with the wrong extension.
    for (const auto* other : {".wav", ".aiff", ".flac", ".ogg", ".mp3", ".m4a"})
        if (ext != other)
            out.push_back({"named " + juce::String(other), other, original});
    return out;
}

// Decodes (and reads the tags of) one file; returns a problem, or empty.
std::string check(const juce::File& file)
{
    try
    {
        const auto started = std::chrono::steady_clock::now();
        auto r = engine::decodeTrack(file);
        const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        if (seconds > 20.0)
            return "took " + std::to_string(seconds) + " s";
        if (r)
        {
            const auto& t = *r.value();
            if (t.audio.getNumChannels() != 2)
                return "decoded to " + std::to_string(t.audio.getNumChannels()) + " channels";
            for (int c = 0; c < 2; ++c)
            {
                const float* p = t.audio.getReadPointer(c);
                for (int i = 0; i < t.numSamples(); ++i)
                    if (!std::isfinite(p[i]))
                        return "a non-finite sample at " + std::to_string(i);
            }
        }
        else if (r.error().empty())
            return "refused without a message";
    }
    catch (const std::exception& e)
    {
        return std::string("decode exception: ") + e.what();
    }
    catch (...)
    {
        return "decode: an unknown exception";
    }
    try
    {
        (void)library::readBasicTags(std::filesystem::path(file.getFullPathName().toWideCharPointer()));
        (void)library::readTrackTags(std::filesystem::path(file.getFullPathName().toWideCharPointer()), true);
    }
    catch (const std::exception& e)
    {
        return std::string("tags exception: ") + e.what();
    }
    catch (...)
    {
        return "an unknown exception";
    }
    return {};
}

juce::File tempFolder()
{
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("devildj-fuzz-" + juce::String(juce::Time::getHighResolutionTicks()));
    dir.createDirectory();
    return dir;
}
} // namespace

TEST_CASE("Decoder fuzz: corrupt files are refused or decode to finite audio, never crash", "[engine][decode][fuzz]")
{
    const auto formats = test::generatedFile("formats");
    if (!formats.getChildFile("ref.wav").existsAsFile())
        SKIP("Test signals not generated; run: python tools/gen_test_signals.py");
    std::mt19937 random(2026);
    const auto dir = tempFolder();
    int files = 0, decoded = 0;
    for (const auto* name : {"ref.wav", "ref.aiff", "ref.flac", "ref.ogg", "ref.mp3", "mono_440.wav"})
    {
        const auto source = formats.getChildFile(name);
        if (!source.existsAsFile())
            continue;
        for (auto& m : mutationsOf(source, random))
        {
            const auto file = dir.getChildFile(juce::String(name).upToFirstOccurrenceOf(".", false, false) + "-" +
                                               juce::String(files) + m.extension);
            REQUIRE(file.replaceWithData(m.data.getData(), m.data.getSize()));
            const auto problem = check(file);
            INFO(name << ", " << m.name);
            CHECK(problem == std::string());
            if (problem.empty() && engine::decodeTrack(file))
                ++decoded;
            ++files;
        }
    }
    // Garbage with every extension, and an empty file.
    for (const auto* ext : {".wav", ".aiff", ".flac", ".ogg", ".mp3", ".m4a", ".aac"})
    {
        juce::MemoryBlock garbage(4096);
        for (std::size_t i = 0; i < garbage.getSize(); ++i)
            static_cast<std::uint8_t*>(garbage.getData())[i] = static_cast<std::uint8_t>(random());
        for (const bool empty : {false, true})
        {
            const auto file = dir.getChildFile(juce::String("garbage-") + (empty ? "empty" : "noise") + ext);
            REQUIRE(file.replaceWithData(garbage.getData(), empty ? 0 : garbage.getSize()));
            const auto problem = check(file);
            INFO(file.getFileName());
            CHECK(problem == std::string());
            CHECK(!engine::decodeTrack(file).isOk());
            ++files;
        }
    }
    INFO(files << " files, " << decoded << " still decoded");
    CHECK(files > 250);
    dir.deleteRecursively();
}

TEST_CASE("Decoder: a float WAV with NaN and infinity decodes to silence there, not to NaN", "[engine][decode][fuzz]")
{
    const auto dir = tempFolder();
    const auto file = dir.getChildFile("nan.wav");
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions{}
                                                      .withSampleRate(48000.0)
                                                      .withNumChannels(2)
                                                      .withBitsPerSample(32)
                                                      .withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
        REQUIRE(writer != nullptr);
        juce::AudioBuffer<float> b(2, 4800);
        for (int i = 0; i < 4800; ++i)
            for (int c = 0; c < 2; ++c)
                b.setSample(c, i, 0.5f * std::sin(0.05f * static_cast<float>(i)));
        b.setSample(0, 100, std::numeric_limits<float>::quiet_NaN());
        b.setSample(1, 200, std::numeric_limits<float>::infinity());
        b.setSample(0, 300, -std::numeric_limits<float>::infinity());
        b.setSample(1, 400, 1.0e30f); // finite but absurd
        REQUIRE(writer->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()));
    }
    auto r = engine::decodeTrack(file);
    REQUIRE(r);
    const auto& t = *r.value();
    REQUIRE(t.numSamples() == 4800);
    float peak = 0.0f;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < t.numSamples(); ++i)
        {
            const float v = t.audio.getSample(c, i);
            REQUIRE(std::isfinite(v));
            peak = std::max(peak, std::abs(v));
        }
    CHECK(t.audio.getSample(0, 100) == 0.0f);
    CHECK(t.audio.getSample(1, 200) == 0.0f);
    CHECK(t.audio.getSample(0, 300) == 0.0f);
    CHECK(peak <= 16.0f); // absurd values are clamped (+24 dB is plenty of headroom for a real file)
    CHECK(std::abs(t.audio.getSample(0, 1000) - 0.5f * std::sin(0.05f * 1000.0f)) < 1e-6f); // the rest untouched
    dir.deleteRecursively();
}
