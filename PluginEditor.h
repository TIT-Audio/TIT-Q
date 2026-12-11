#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Escala de dB del grafico: arrastrar arriba/abajo la sube/baja, doble clic para escribir el valor (como los controles de TIT MB)
struct DbRangeBox : public juce::Component, public juce::SettableTooltipClient
{
    std::function<void (double)> onChange;
    double value = 12.0;
    static constexpr double kMin = 1.0, kMax = 60.0;

    void setValue (double v, bool notify)
    {
        v = juce::jlimit (kMin, kMax, std::round (v));
        if (v == value) return;
        value = v; repaint();
        if (notify && onChange) onChange (value);
    }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.f);
        g.setColour (findColour (juce::ComboBox::backgroundColourId)); g.fillRoundedRectangle (r, 4.f);
        g.setColour (findColour (juce::ComboBox::outlineColourId));    g.drawRoundedRectangle (r, 4.f, 1.f);
        g.setColour (findColour (juce::ComboBox::textColourId));
        g.setFont (juce::Font (juce::FontOptions ((float) getHeight() * 0.55f, juce::Font::bold)));
        g.drawText (juce::String (juce::CharPointer_UTF8 ("\xc2\xb1")) + juce::String ((int) value) + " dB", getLocalBounds(), juce::Justification::centred);
    }
    void mouseDown (const juce::MouseEvent& e) override { startValue = value; startY = e.position.y; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (editor != nullptr) return;
        setValue (startValue + (startY - e.position.y) / 4.0, true);   // 4 px = 1 dB
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { setValue (value + (w.deltaY > 0 ? 1.0 : -1.0), true); }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (editor != nullptr) return;
        editor = std::make_unique<juce::TextEditor>();
        editor->setBounds (getLocalBounds().reduced (2));
        editor->setJustification (juce::Justification::centred);
        editor->setInputRestrictions (4, "0123456789.");
        editor->setText (juce::String ((int) value), false);
        editor->selectAll();
        auto finish = [this] {
            if (editor == nullptr) return;
            const double v = editor->getText().getDoubleValue();
            if (v > 0.0) setValue (v, true);
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<DbRangeBox> (this)] { if (safe != nullptr) safe->editor.reset(); });
            editor->setVisible (false);
        };
        editor->onReturnKey = finish; editor->onFocusLost = finish;
        editor->onEscapeKey = [this] { if (editor != nullptr) { editor->setVisible (false); juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<DbRangeBox> (this)] { if (safe != nullptr) safe->editor.reset(); }); } };
        addAndMakeVisible (*editor);
        editor->grabKeyboardFocus();
    }
private:
    double startValue = 12.0; float startY = 0.f;
    std::unique_ptr<juce::TextEditor> editor;
};

class TitQEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TitQEditor (TitQProcessor&);
    ~TitQEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void emptyClick (juce::Point<float> pos);   // clic sin arrastre en una zona vacía: crea una banda (o la zona de 2 clics)
    void deleteSelection();
    void copyBands();                           // copia las bandas seleccionadas al portapapeles (texto), para pegarlas en otra instancia
    void pasteBands();                          // pega las bandas del portapapeles en las primeras bandas libres                     // borra las bandas seleccionadas con el recuadro (o la banda activa)
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct TitLaf : juce::LookAndFeel_V4
    {
        TitLaf();
        void drawLabel (juce::Graphics&, juce::Label&) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    };

    // Slider cuyo recorrido (de tope a tope) puede acotarse a [lo, hi]: el mando llega al tope justo en esos valores
    struct LimitedSlider : juce::Slider
    {
        double lo = -1.0, hi = -1.0;    // hi <= lo: sin acotar
        bool limited() const noexcept { return hi > lo; }
        double valueToProportionOfLength (double v) override
        {
            if (! limited()) return juce::Slider::valueToProportionOfLength (v);
            const double pl = juce::Slider::valueToProportionOfLength (lo), ph = juce::Slider::valueToProportionOfLength (hi);
            return juce::jlimit (0.0, 1.0, (juce::Slider::valueToProportionOfLength (juce::jlimit (lo, hi, v)) - pl) / (ph - pl));
        }
        double proportionOfLengthToValue (double p) override
        {
            if (! limited()) return juce::Slider::proportionOfLengthToValue (p);
            const double pl = juce::Slider::valueToProportionOfLength (lo), ph = juce::Slider::valueToProportionOfLength (hi);
            return juce::jlimit (lo, hi, juce::Slider::proportionOfLengthToValue (pl + juce::jlimit (0.0, 1.0, p) * (ph - pl)));
        }
    };

    struct Knob
    {
        LimitedSlider s;
        juce::Label l;
        std::unique_ptr<SliderAtt> att;
    };

    int  boobStepped = 0;     // 0 = no; 1 = BOOBTEC Low (4 pasos); 2 = BOOBTEC High (7 pasos)              // el mando de frecuencia esta en modo BOOBTEC (4 pasos 20/30/60/100)
    void setBoobtecFreqKnob (int mode);
    void timerCallback() override;
    void selectBand (int b);
    void updateEnabledStates();
    void openSettings();
    static juce::File eqPresetDir();
    void refreshEqPresets();
    void loadEqPreset (const juce::String& name);
    void askSaveEqPreset();
    void saveEqPreset (const juce::String& name);
    void askDeleteEqPreset();
    void showPresetMenu();
    std::unique_ptr<juce::XmlElement> makePresetXml() const;
    bool applyPresetXml (juce::XmlElement xml);

    // estado de las bandas
    bool isBandUsed (int band) const;      // la banda está creada
    bool isBandOn (int band) const;        // creada y encendida
    bool isDynActive (int band) const;
    bool isFreeScOn (int band) const;
    int  firstFreeBand() const;            // primera banda libre (creación secuencial 1..32)
    float dbRange() const;
    // colores de las sombras dinámicas por banda (ajustables en Settings, como en TIT MB)
    juce::Colour slotCol[titq::kNumBands];
    juce::Colour spColour { 0xff3f8cff };         // sombra del SP (azul por defecto; se cambia en Settings)
    struct ColRange { double lo = 0, hi = 0; juce::Colour c; bool valid = false; } colRanges[6];
    int colMode = 0;                              // 0 = por banda, 1 = por rango de frecuencia
    void reloadColours();
    juce::Colour bandColour (int b) const;
    double gScale = 12.0;                        // escala de dB visible (±3..±30), como TIT MB
    void growScaleTo (double db);                // modo "crece sola": sube la escala al siguiente paso si hace falta

    // crear / borrar bandas
    void setParamGesture (const juce::String& id, float realValue);
    void resetBandParams (int band);
    int  createNewBandAt (juce::Point<float> pos);
    int  zoneAt (juce::Point<float> pos) const;
    int  createZoneBand (juce::Point<float> pos, int zone);
    juce::uint32 lastCreateMs = 0;
    juce::uint32 lastZoneClickMs = 0;
    juce::Point<float> lastZoneClickPos;
    int  createBand (float freq, float gainDb, const juce::String& typeName, float slope);
    void deleteBand (int band);

    // geometría de la gráfica
    juce::Rectangle<float> displayArea() const;
    juce::Rectangle<float> scStrip() const;   // barra inferior del sidechain libre
    float freqToX (float f) const;
    float xToFreq (float x) const;
    float dbToY (float db) const;
    float yToDb (float y) const;
    bool nodeIsDraggableInGain (int type) const;
    juce::Point<float> nodePosition (int band) const;
    int findNode (juce::Point<float> p) const;
    void setParam (const juce::String& id, float realValue);
    void toggleParam (const juce::String& id);
    void buildSpectrumPaths (const titspec::StereoSpectrum& sp,
                             juce::Path& line, juce::Path& fill) const;

    TitQProcessor& proc;
    TitLaf laf;
    juce::Image background;
    double scale = 1.0;
    double viewFs = 44100.0;     // frecuencia de muestreo real del filtrado (con oversampling) para dibujar la curva

    // globales
    juce::ComboBox osBox, phaseBox, lpqBox;
    DbRangeBox dbBox;
    juce::TextButton settingsBtn { "Settings" };
    juce::ComboBox eqPresetBox;
    juce::TextButton eqSaveBtn { "Save" }, eqDelBtn { "Delete" }, eqMenuBtn { "..." };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Slider outSlider;
    juce::Label outLabel;
    std::unique_ptr<ComboAtt> osAtt, dbAtt, phaseAtt, lpqAtt;
    std::unique_ptr<SliderAtt> outAtt;

    // banda seleccionada
    int selected = 0;
    std::array<juce::TextButton, titq::kNumBands> bandButtons;
    juce::ComboBox typeBox, scSrcBox, dirBox, chBox, spDirBox, spSrcBox;
    juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" }, abBtn { "A" }, abCopyBtn { "A>B" };
    juce::ToggleButton agBtn { "Auto Gain" };
    std::unique_ptr<ButtonAtt> agAtt;
    juce::ToggleButton onBtn { "On" }, soloBtn { "Solo" }, dynBtn { "Dynamic" }, spBtn { "SP" }, freeBtn { "Free SC detect" }, spFreeBtn { "SP Free SC" }, spTiltBtn { "Tilt" };
    juce::TextButton deleteBtn { "Delete" };
    juce::TextButton typeBtn, prevBtn { "<" }, nextBtn { ">" }, closeBtn { "x" };   // panel de banda: forma (menu de curvas), banda anterior/siguiente, cerrar panel
    juce::TextButton bandBtn;              // "Banda: N": desplegable en 3 columnas (4 columnas de 8)
    void showBandMenu();
    bool panelOpen = true;                 // el panel de la banda seleccionada se ve (se cierra con la x y se vuelve a abrir al elegir una banda)
    juce::Rectangle<int> panelRect;        // zona que ocupa el panel (vacia si no se ve)
    void showTypeMenu();
    void layoutPanel();
    juce::Label scWarn;
    std::unique_ptr<ComboAtt> typeAtt, scSrcAtt, dirAtt, chAtt, spDirAtt, spSrcAtt;
    std::unique_ptr<ButtonAtt> onAtt, soloAtt, dynAtt, freeAtt, spAtt, spFreeAtt, spTiltAtt;

    // freq gain q slope boost atten | range thr ratio attack release knee scfreq scq
    enum { kFreq, kGain, kQ, kSlope, kBoost, kAtten, kRange, kThr, kRatio, kAttack, kRelease, kKnee, kScFreq, kScQ,
           kSpThr, kSpDepth, kSpRatio, kSpKnee, kSpAtt, kSpRel, kSpDens, kSpLo, kSpHi, kSpScFreq, kSpScQ, kNumKnobs };
    std::array<Knob, kNumKnobs> knobs;

    // curva
    std::array<titq::EqBand, titq::kNumBands> viewBands;   // curva en vivo (con la dinámica actuando)
    std::array<titq::EqBand, titq::kNumBands> fullBands;   // curva con la dinámica a fondo (rango completo): su hueco con la estática es la sombra de color
    std::array<titq::EqBand, titq::kNumBands> ghostBands;  // curva estática (dinámica en reposo)
    int lastTypeSeen = -1;
    int dragBand = -1;
    // selección con recuadro (arrastrar en una zona vacía) y selección múltiple (Mayús/Ctrl + clic en un nodo)
    int histTick = 0;
    // anchura estéreo y lookahead, piano y "spectrum grab"
    juce::Slider widthSlider, laSlider;
    juce::Label widthLbl, laLbl;
    std::unique_ptr<SliderAtt> widthAtt, laAtt;
    juce::ToggleButton pianoBtn { "Piano" };
    bool showPiano = false, dragFreqLocked = false, dragPiano = false;
    juce::Rectangle<float> pianoRect() const;
    double pianoSnap (double f) const;           // frecuencia de la nota más cercana
    double spectrumPeakNear (double f) const;    // frecuencia del pico del espectro cerca de f (1/3 de octava a cada lado)
    int hzMinSet = 20, hzMaxSet = 21000;       // rango de frecuencias de la gráfica (Ajustes)
    float fMinView() const;
    float fMaxView() const;
    uint32_t multiSel = 0;                       // bit b = banda b seleccionada
    bool marqueeActive = false, marqueeMoved = false, marqueeAdd = false;
    juce::Point<float> marqueeStart, marqueeNow;
    float dragStartY = 0.f, dragBoost0 = 0.f;   // BOOBTEC: arrastrar el nodo arriba/abajo mueve el control Boost (BOOB)
    bool dragSc = false;

    // analizador
    titspec::StereoSpectrum specPre, specPost; double specFs = 0;
    bool specFft = true;                         // FFT (curva) o barritas (RTA), como en TIT METER; se recuerda entre sesiones
    juce::TextButton specModeBtn { "FFT" };
    int tick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TitQEditor)
};
