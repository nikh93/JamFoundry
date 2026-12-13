#include <juce_gui_basics/juce_gui_basics.h>

#include "../src/daw/Arrangement.h"
#include "../src/daw/ArrangementController.h"

using namespace daw;

/** What a project file keeps beside the tracks (the session: live sound and view)
    and how a project is made to stand on its own. */
class ProjectTests final : public juce::UnitTest
{
public:
    ProjectTests() : UnitTest("Projects: session and own files", "DAW") {}

    void runTest() override
    {
        const juce::ScopedJuceInitialiser_GUI gui;
        juce::AudioDeviceManager devices;
        ArrangementEngine engine;
        engine.prepare(48000.0, 256);
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("JamFoundryProjects-" + juce::Uuid().toString());

        beginTest("The session is saved with the project and handed back when it opens");
        {
            ArrangementController controller(engine, devices, [] { return 0; });
            juce::ValueTree restored("none");
            int restores = 0;
            controller.setSessionHooks([]
                                       {
                                           juce::ValueTree session("Session");
                                           juce::ValueTree sound("Sound");
                                           sound.setProperty("amp", "Plexi", nullptr);
                                           session.addChild(sound, -1, nullptr);
                                           return session;
                                       },
                                       [&](const juce::ValueTree& session) { restored = session.createCopy(); ++restores; });
            const auto file = root.getChildFile("Song/Song.tonproj");
            expect(controller.saveAs(file).wasOk());
            const auto xml = juce::XmlDocument::parse(file);
            expect(xml != nullptr && xml->getChildByName("Session") != nullptr, "the file holds the session");
            expect(controller.openProject(file).wasOk());
            expectEquals(restores, 1);
            expectEquals(restored.getChildWithName("Sound").getProperty("amp").toString(), juce::String("Plexi"));
            expect(! controller.hasUnsavedChanges(), "restoring is not a change");

            // A project from before: no session, the hook hears an invalid tree.
            auto tree = juce::ValueTree::fromXml(*xml);
            tree.removeChild(tree.getChildWithName("Session"), nullptr);
            const auto old = root.getChildFile("Alt/Alt.tonproj");
            old.getParentDirectory().createDirectory();
            expect(tree.createXml()->writeTo(old));
            expect(controller.openProject(old).wasOk());
            expectEquals(restores, 2);
            expect(! restored.isValid());
            expect(controller.state().tracks.size() == fromValueTree(tree, old.getParentDirectory()).tracks.size(), "the arrangement reads as before");
        }

        beginTest("The project generation rises on new and open, not on save as");
        {
            ArrangementController controller(engine, devices, [] { return 0; });
            const auto first = controller.projectGeneration();
            controller.newProject();
            expectEquals(controller.projectGeneration(), first + 1);
            const auto file = root.getChildFile("Gen/Gen.tonproj");
            expect(controller.saveAs(file).wasOk());
            expectEquals(controller.projectGeneration(), first + 1, "the same project under a name");
            expect(controller.saveAs(root.getChildFile("Gen2/Gen2.tonproj")).wasOk());
            expectEquals(controller.projectGeneration(), first + 1, "and under another name");
            expect(controller.openProject(file).wasOk());
            expectEquals(controller.projectGeneration(), first + 2);
            expect(! controller.openProject(root.getChildFile("fehlt.tonproj")).wasOk());
            expectEquals(controller.projectGeneration(), first + 2, "a failed open changes nothing");
            controller.newProject();
            expectEquals(controller.projectGeneration(), first + 3, "new from an unsaved project is another project too");
        }

        beginTest("Saving with all files copies imported audio into the project");
        {
            ArrangementController controller(engine, devices, [] { return 0; });
            const auto outsideFile = root.getChildFile("Anderswo/riff.wav");
            outsideFile.getParentDirectory().createDirectory();
            {
                juce::AudioBuffer<float> buffer(1, 4800);
                for (int index = 0; index < buffer.getNumSamples(); ++index)
                    buffer.setSample(0, index, 0.25f * std::sin(0.05f * static_cast<float>(index)));
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(new juce::FileOutputStream(outsideFile), 48000.0, 1, 24, {}, 0));
                expect(writer != nullptr && writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples()));
            }
            expect(controller.saveAs(root.getChildFile("Erst/Erst.tonproj")).wasOk());
            const auto clips = [&]
            {
                size_t count = 0;
                for (const auto& track : controller.state().tracks)
                    count += track.clips.size();
                return count;
            };
            controller.importFiles({ outsideFile }, -1, 0);
            for (int round = 0; round < 200 && clips() == 0; ++round)
                juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
            expectEquals(static_cast<int>(clips()), 1);
            expect(controller.filesOutsideProject() == juce::Array<juce::File> { outsideFile }, "an imported WAV is played where it is");

            expect(controller.saveAs(root.getChildFile("Erst/Erst.tonproj")).wasOk());
            expectEquals(controller.filesOutsideProject().size(), 1, "a plain save leaves it there");

            const auto target = root.getChildFile("Eigen/Eigen.tonproj");
            expect(controller.saveAs(target, true).wasOk());
            expect(controller.filesOutsideProject().isEmpty(), "with all files nothing is outside any more");
            const auto copied = target.getSiblingFile("Audio").getChildFile("Import").getChildFile("riff.wav");
            expect(copied.existsAsFile());
            const auto saved = juce::ValueTree::fromXml(*juce::XmlDocument::parse(target));
            juce::ValueTree clip;
            for (const auto& track : saved)
                if (track.getChildWithName("Clip").isValid())
                    clip = track.getChildWithName("Clip");
            expectEquals(clip.getProperty("file").toString(), juce::String("Audio/Import/riff.wav"));
            expect(static_cast<bool>(clip.getProperty("relative")));
            expect(outsideFile.existsAsFile(), "the original stays");
        }
        root.deleteRecursively();
    }
};

static ProjectTests projectTests;
