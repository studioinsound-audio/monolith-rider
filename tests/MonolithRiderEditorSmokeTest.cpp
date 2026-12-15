#include "../src/PluginProcessor.h"
#include "../src/PluginEditor.h"
#include "../libs/obelisk_ui/ObeliskTheme.h"
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::String dumpPath;
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (std::string(argv[i]) == "--dump")
            dumpPath = juce::String(argv[i + 1]);
    }

    std::cout << "[UI SMOKE TEST] Instantiating MonolithRiderAudioProcessor\n";
    auto proc = std::make_unique<obelisk::rider::MonolithRiderAudioProcessor>();
    proc->prepareToPlay(48000.0, 512);

    // Feed audio blocks to populate VUs and ScopeFifo before opening Editor
    {
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        double phase = 0.0;
        for (int b = 0; b < 20; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.17f * static_cast<float>(std::sin(phase));
                phase += 0.05;
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            proc->processBlock(buf, midi);
        }
    }

    std::cout << "[UI SMOKE TEST] Checking embedded InSound audio vector logo\n";
    {
        auto logoDrawable = obelisk::ui::createInSoundLogoDrawable();
        if (logoDrawable == nullptr || logoDrawable->getDrawableBounds().isEmpty())
        {
            std::cerr << "[FAIL] InSound SVG logo drawable returned null or empty bounds\n";
            return 1;
        }
    }

    std::cout << "[UI SMOKE TEST] Creating Editor\n";
    std::unique_ptr<juce::AudioProcessorEditor> editor(proc->createEditor());
    if (editor == nullptr)
    {
        std::cerr << "[FAIL] createEditor() returned nullptr\n";
        return 1;
    }

    for (const auto& sz : { juce::Point<int>(780, 439), juce::Point<int>(1040, 585), juce::Point<int>(1400, 788) })
    {
        editor->setSize(sz.x, sz.y);
        editor->resized();

        juce::Image canvas(juce::Image::ARGB, sz.x, sz.y, true);
        juce::Graphics g(canvas);
        editor->paintEntireComponent(g, true);
    }

    std::cout << "[UI SMOKE TEST] Exercising Auto-Learn while Editor is alive\n";
    proc->startAutoLearn();
    {
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        for (int b = 0; b < 30; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.15f * std::sin(0.04f * static_cast<float>(i));
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            proc->processBlock(buf, midi);
        }
    }
    const auto calib = proc->stopAndApplyAutoLearn();
    if (!calib.valid)
    {
        std::cerr << "[FAIL] Auto-Learn returned invalid on active audio\n";
        return 1;
    }

    {
        juce::Image canvas(juce::Image::ARGB, 1040, 585, true);
        juce::Graphics g(canvas);
        editor->setSize(1040, 585);
        editor->paintEntireComponent(g, true);
    }

    std::cout << "[UI SMOKE TEST] Testing tooltip preference persistence and Editor re-open\n";
    proc->setTooltipsEnabled(false);
    juce::MemoryBlock stateBlob;
    proc->getStateInformation(stateBlob);
    editor.reset();

    proc->setTooltipsEnabled(true);
    proc->setStateInformation(stateBlob.getData(), static_cast<int>(stateBlob.getSize()));
    if (proc->isTooltipsEnabled())
    {
        std::cerr << "[FAIL] showTooltips=false was not restored by setStateInformation\n";
        return 1;
    }

    editor.reset(proc->createEditor());
    if (editor == nullptr)
    {
        std::cerr << "[FAIL] re-creating Editor failed\n";
        return 1;
    }
    proc->setTooltipsEnabled(true);
    {
        editor->setVisible(true);
        editor->setSize(1040, 585);
        editor->resized();
        juce::Image canvas(juce::Image::ARGB, 1040, 585, true, juce::SoftwareImageType());
        juce::Graphics g(canvas);
        editor->paintEntireComponent(g, false);

        if (dumpPath.isNotEmpty())
        {
            juce::File outFile(dumpPath);
            if (outFile.getParentDirectory().createDirectory())
            {
                outFile.deleteFile();
                juce::FileOutputStream stream(outFile);
                if (stream.openedOk())
                {
                    juce::PNGImageFormat png;
                    png.writeImageToStream(canvas, stream);
                    std::cout << "[UI SMOKE TEST] Dumped PNG to " << dumpPath << "\n";
                }
            }
        }
    }

    std::cout << "[UI SMOKE TEST] Tearing down Editor and Processor\n";
    editor.reset();
    proc.reset();

    std::cout << "UI EDITOR SMOKE TEST PASSED.\n";
    return 0;
}
