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
    juce::String dumpSmallPath;
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (std::string(argv[i]) == "--dump")
            dumpPath = juce::String(argv[i + 1]);
        else if (std::string(argv[i]) == "--dump-small")
            dumpSmallPath = juce::String(argv[i + 1]);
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

    std::cout << "[UI SMOKE TEST] Creating Editor and verifying AffineTransform proportional scaling\n";
    std::unique_ptr<juce::AudioProcessorEditor> editor(proc->createEditor());
    if (editor == nullptr)
    {
        std::cerr << "[FAIL] createEditor() returned nullptr\n";
        return 1;
    }

    editor->setVisible(true);
    for (const auto& sz : { juce::Point<int>(720, 405), juce::Point<int>(1040, 585), juce::Point<int>(1560, 878) })
    {
        editor->setSize(sz.x, sz.y);
        editor->resized();

        juce::Image canvas(juce::Image::ARGB, sz.x, sz.y, true, juce::SoftwareImageType());
        juce::Graphics g(canvas);
        editor->paintEntireComponent(g, false);
    }

    std::cout << "[UI SMOKE TEST] Exercising all 5 UI languages on live Editor\n";
    if (auto* riderEditor = dynamic_cast<obelisk::rider::MonolithRiderAudioProcessorEditor*>(editor.get()))
    {
        editor->setSize(1040, 585);
        editor->resized();
        for (int l = 0; l < obelisk::state::kLanguageCount; ++l)
        {
            riderEditor->applyLanguage(static_cast<obelisk::state::Language>(l), false);
            juce::Image canvas(juce::Image::ARGB, 1040, 585, true, juce::SoftwareImageType());
            juce::Graphics g(canvas);
            riderEditor->paintEntireComponent(g, false);
        }
        riderEditor->applyLanguage(obelisk::state::Language::English, false);
    }
    else
    {
        std::cerr << "[FAIL] Editor is not MonolithRiderAudioProcessorEditor\n";
        return 1;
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
    editor->setVisible(true);

    auto dumpSizeToPng = [&](int w, int h, const juce::String& targetPath)
    {
        editor->setSize(w, h);
        editor->resized();
        juce::Image canvas(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g(canvas);
        editor->paintEntireComponent(g, false);

        if (targetPath.isNotEmpty())
        {
            juce::File outFile(targetPath);
            if (outFile.getParentDirectory().createDirectory())
            {
                outFile.deleteFile();
                juce::FileOutputStream stream(outFile);
                if (stream.openedOk())
                {
                    juce::PNGImageFormat png;
                    png.writeImageToStream(canvas, stream);
                    std::cout << "[UI SMOKE TEST] Dumped " << w << "x" << h << " PNG to " << targetPath << "\n";
                }
            }
        }
    };

    dumpSizeToPng(720, 405, dumpSmallPath);
    dumpSizeToPng(1040, 585, dumpPath);

    std::cout << "[UI SMOKE TEST] Tearing down Editor and Processor\n";
    editor.reset();
    proc.reset();

    std::cout << "UI EDITOR SMOKE TEST PASSED.\n";
    return 0;
}
