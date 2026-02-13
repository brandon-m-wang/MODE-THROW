#pragma once

#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

//==============================================================================
struct SinglePageBrowser : juce::WebBrowserComponent
{
    using WebBrowserComponent::WebBrowserComponent;

    bool pageAboutToLoad (const juce::String& newURL) override
    {
        return newURL == getResourceProviderRoot();
    }
};

//==============================================================================
class AudioPluginAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                               private juce::Timer
{
public:
    explicit AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor&);
    ~AudioPluginAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

private:
    AudioPluginAudioProcessor& processorRef;

    SinglePageBrowser webComponent {
        juce::WebBrowserComponent::Options{}
            .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
            .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)))
            .withNativeIntegrationEnabled()
            .withNativeFunction ("paramDragStart", [this] (const juce::Array<juce::var>& args,
                                                            juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                if (args.size() >= 1)
                    if (auto* param = processorRef.apvts.getParameter (args[0].toString()))
                        param->beginChangeGesture();
                complete ({});
            })
            .withNativeFunction ("setParam", [this] (const juce::Array<juce::var>& args,
                                                      juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                if (args.size() >= 2)
                {
                    auto name = args[0].toString();
                    auto value = static_cast<float> (args[1]);
                    if (auto* param = processorRef.apvts.getParameter (name))
                        param->setValueNotifyingHost (value);
                }
                complete ({});
            })
            .withNativeFunction ("paramDragEnd", [this] (const juce::Array<juce::var>& args,
                                                          juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                if (args.size() >= 1)
                    if (auto* param = processorRef.apvts.getParameter (args[0].toString()))
                        param->endChangeGesture();
                complete ({});
            })
            .withNativeFunction ("getParams", [this] (const juce::Array<juce::var>&,
                                                       juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                auto* obj = new juce::DynamicObject();
                juce::StringArray names {
                    "reverbSize", "reverbDamping",
                    "modCharacter", "modRate", "modDepth", "modFeedback", "modWidth",
                    "filterCutoff", "filterResonance", "filterMode", "filterLfoAmount",
                    "ottAmount",
                    "reverbBypass", "modBypass", "filterBypass", "ottBypass",
                    "dryWet", "outputGain"
                };
                for (auto& name : names)
                    if (auto* p = processorRef.apvts.getParameter (name))
                        obj->setProperty (name, p->getValue());
                complete (juce::var (obj));
            })
            .withResourceProvider ([this] (const auto& url) { return getResource (url); })
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessorEditor)
};
