#pragma once
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Selector de canal (como Pro-Q): boton con icono de dos circulos, punto de color y nombre; el desplegable lista Left/Right/Stereo/Mid/Side con sus iconos
// Ids del ComboBox: 1 ST, 2 M, 3 S, 4 L, 5 R (= valor de chmode + 1)
class ChannelBox : public juce::ComboBox
{
public:
    ChannelBox() { setColour (juce::ComboBox::textColourId, juce::Colours::transparentBlack); setColour (juce::ComboBox::arrowColourId, juce::Colours::transparentBlack); }
    static juce::Colour dotColour (int id)
    {   switch (id) { case 4: return juce::Colours::white; case 5: return juce::Colour (0xffff4a4a); case 1: return juce::Colour (0xffffb020);
                      case 2: return juce::Colour (0xff3fd75a); default: return juce::Colour (0xff3aa0ff); } }
    static juce::String nameOf (int id)
    {   switch (id) { case 4: return "Left"; case 5: return "Right"; case 1: return "Stereo"; case 2: return "Mid"; default: return "Side"; } }
    // icono: dos circulos solapados; segun el modo se resalta la parte que se procesa
    static void drawIcon (juce::Graphics& g, juce::Rectangle<float> r, int id, juce::Colour col)
    {
        const float d = r.getHeight() * 0.72f, off = r.getWidth() * 0.22f;
        const float cy = r.getCentreY() - d * 0.5f;
        const juce::Rectangle<float> a (r.getCentreX() - off - d * 0.5f + off * 0.0f, cy, d, d), b (r.getCentreX() + off - d * 0.5f, cy, d, d);
        const auto dim = col.withAlpha (0.45f);
        juce::Path pa, pb; pa.addEllipse (a); pb.addEllipse (b);
        const float th = juce::jmax (1.f, r.getHeight() * 0.09f);
        if (id == 2 || id == 3)   // Mid: la zona comun rellena; Side: las zonas de los lados rellenas
        {
            juce::Path both; both.addEllipse (a); both.addEllipse (b);
            if (id == 3) { g.setColour (col.withAlpha (0.55f)); g.fillPath (both, juce::AffineTransform()); }   // (relleno par/impar: abajo se recorta la zona comun)
            else         { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (pa); juce::Path lens = pb; g.setColour (col.withAlpha (0.65f)); g.fillPath (lens); }
            if (id == 3) { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (pa); g.setColour (juce::Colour (0xff10040b)); g.fillPath (pb); g.setColour (col.withAlpha (0.9f)); g.strokePath (pb, juce::PathStrokeType (th)); }
        }
        g.setColour (id == 4 || id == 1 || id == 2 || id == 3 ? col : dim); g.strokePath (pa, juce::PathStrokeType (th));
        g.setColour (id == 5 || id == 1 || id == 2 || id == 3 ? col : dim); g.strokePath (pb, juce::PathStrokeType (th));
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        const auto pink = juce::Colour (0xffff3fb0);
        g.setColour (juce::Colour (0xff10040b).withAlpha (0.85f)); g.fillRoundedRectangle (r, 5.f);
        g.setColour (pink.withAlpha (isMouseOver() ? 0.95f : 0.6f)); g.drawRoundedRectangle (r, 5.f, 1.f);
        const int id = juce::jlimit (1, 5, getSelectedId() > 0 ? getSelectedId() : 1);
        const float h = r.getHeight();
        drawIcon (g, { r.getX() + 6.f, r.getY(), h * 1.25f, h }, id, juce::Colours::white);
        const float dx = r.getX() + 6.f + h * 1.25f + 4.f;
        g.setColour (dotColour (id)); g.fillEllipse (dx, r.getCentreY() - h * 0.11f, h * 0.22f, h * 0.22f);
        g.setColour (juce::Colours::white); g.setFont (juce::Font (juce::FontOptions (h * 0.52f, juce::Font::bold)));
        g.drawText (nameOf (id), juce::Rectangle<float> (dx + h * 0.22f + 5.f, r.getY(), r.getRight() - dx - h * 0.22f - 8.f, h), juce::Justification::centredLeft);
    }
    void showPopup() override
    {
        juce::PopupMenu m;
        m.setLookAndFeel (&getLookAndFeel());
        const int h = getHeight();
        for (int id : { 4, 5, 1, 2, 3 })
        {
            juce::Image img (juce::Image::ARGB, h * 2 + 8, h, true);
            { juce::Graphics g (img); drawIcon (g, { 0.f, 0.f, (float) h * 1.25f, (float) h }, id, juce::Colours::white);
              g.setColour (dotColour (id)); g.fillEllipse ((float) h * 1.25f + 4.f, (float) h * 0.5f - (float) h * 0.11f, (float) h * 0.22f, (float) h * 0.22f); }
            juce::PopupMenu::Item it (nameOf (id));
            it.itemID = id; it.isTicked = (getSelectedId() == id);
            it.image = std::make_unique<juce::DrawableImage> (img);
            m.addItem (it);
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()).withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::upwards),
                         [safe = juce::Component::SafePointer<ChannelBox> (this)] (int r) { if (r > 0 && safe != nullptr) safe->setSelectedId (r, juce::sendNotificationSync); });
    }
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
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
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
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    };

    // Slider cuyo recorrido (de tope a tope) puede acotarse a [lo, hi]: el mando llega al tope justo en esos valores
    struct LimitedSlider : juce::Slider
    {
        double lo = -1.0, hi = -1.0;    // hi <= lo: sin acotar
        std::function<void()> onDblClick;   // doble clic: el editor abre la caja para escribir el valor
        void mouseDoubleClick (const juce::MouseEvent& e) override { if (onDblClick) onDblClick(); else juce::Slider::mouseDoubleClick (e); }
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

    // flecha de desplegar (abajo = cerrado, arriba = abierto), dibujada a mano para no depender de la tipografia
    struct ArrowToggle : juce::Button
    {
        ArrowToggle() : juce::Button ("expand") { setClickingTogglesState (true); }
        void paintButton (juce::Graphics& g, bool over, bool) override
        {
            const auto b = getLocalBounds().toFloat().reduced (0.5f);
            g.setColour (juce::Colour (0xff10040b).withAlpha (over ? 0.55f : 0.35f)); g.fillRoundedRectangle (b, 4.f);
            g.setColour (juce::Colour (0xffff2e9a).withAlpha (0.75f));               g.drawRoundedRectangle (b, 4.f, 1.f);
            const auto c = b.getCentre(); const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.2f;
            juce::Path p;
            if (getToggleState()) p.addTriangle (c.x - r, c.y + r * 0.6f, c.x + r, c.y + r * 0.6f, c.x, c.y - r * 0.8f);
            else                  p.addTriangle (c.x - r, c.y - r * 0.6f, c.x + r, c.y - r * 0.6f, c.x, c.y + r * 0.8f);
            g.setColour (juce::Colour (0xffff7ac0)); g.fillPath (p);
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
    void showValueEditor (int k, juce::Rectangle<int> over = {});
    juce::String shortCaption (int i) const;
    void edgeGrow (bool atEdge);          // la escala de dB sube un paso solo si se mantiene el arrastre en el borde un rato (como Pro-Q, sin disparar)
    juce::uint32 edgeSince = 0, shrinkSince = 0; int growMs = 600, animMs = 400; bool shrinkOn = true; double baseScale = 12.0;   // baseScale: escala elegida a mano / de arranque (la escala no baja de ahi)
    void edgeShrink();
    void showScale();
    std::vector<std::pair<int, juce::Rectangle<int>>> knobCaps;   // mando -> zona de su rotulo (se dibuja a mano debajo del mando)
    juce::Label valueEd; int editKnob = -1;
    int holdBand = -1; juce::uint32 holdUntil = 0; int popupMs = 800;   // indicador del nodo que se queda un momento
    bool nodePopup (int pb, juce::Rectangle<float>& box, juce::String* txt, int* knobOf, int& n) const;
    int popupBand() const;
    float opPanel = 0.30f, opFill = 1.f, opShadow = 1.f, opNode = 0.45f;          // opacidades editables en Ajustes
    bool panelClosed = false; int sectionSel = 1;   // seccion abierta del panel: 1 dinamica, 2 SP
    juce::TextButton closeBtn { "x" };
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
    bool scFreeActive (juce::String& fId, juce::String& qId) const;   // sidechain libre de la dinamica o del SP de la banda activa (el de la dinamica manda)
    int  firstFreeBand() const;            // primera banda libre (creación secuencial 1..32)
    float dbRange() const;
    // colores de las sombras dinámicas por banda (ajustables en Settings, como en TIT MB)
    juce::Colour slotCol[titq::kNumBands];
    juce::Colour spColour { 0xff3f8cff };         // sombra del SP (azul por defecto; se cambia en Settings)
    struct ColRange { double lo = 0, hi = 0; juce::Colour c; bool valid = false; } colRanges[6];
    int colMode = 0;                              // 0 = por banda, 1 = por rango de frecuencia
    void reloadColours();
    juce::Colour bandColour (int b) const;
    double gScale = 12.0, gShown = 12.0;           // gScale = escala objetivo; gShown = la que se ve (se acerca suave, sin saltos)                        // escala de dB visible (±3..±30), como TIT MB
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
    static void scEdges (double f0, double q, double& f1, double& f2);
    void scApply (const juce::String& fId, const juce::String& qId, double f1, double f2);
    juce::Rectangle<float> scStrip() const;   // barra inferior del sidechain libre
    float freqToX (float f) const;
    float xToFreq (float x) const;
    float dbToY (float db) const;
    float yToDb (float y) const;
    bool nodeIsDraggableInGain (int type) const;
    juce::Point<float> nodePosition (int band) const;
    int findNode (juce::Point<float> p) const;
    int findDynCurve (juce::Point<float> p, bool inside = false) const;          // banda dinamica cuya curva de rango (la "sombra") esta bajo el puntero, o -1
    void showRangeEditor (int b, bool sp = false);
    void applyRangeEditor();
    void closeRangeEditor();
    bool rangeEditSp = false;
    int rangeEditBand = -1;                            // doble clic en esa curva: escribir el rango en dB
    void setParam (const juce::String& id, float realValue);
    void toggleParam (const juce::String& id);
    void buildSpectrumPaths (const titspec::StereoSpectrum& sp,
                             juce::Path& line, juce::Path& fill) const;

    TitQProcessor& proc;
    TitLaf laf;
    juce::Image background;
    double scale = 1.0;
    double panelScale = 1.0;
    double panelWShown = 0.0; int panelWTarget = 0; bool animPanel = true; float sectionAlpha = 1.f; int secSide = 1;   // animacion del ancho del panel   // escala fija del panel de la banda
    double viewFs = 44100.0;     // frecuencia de muestreo real del filtrado (con oversampling) para dibujar la curva

    // globales
    juce::ComboBox osBox, dbBox, phaseBox, lpqBox;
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
    juce::ComboBox typeBox, scSrcBox, dirBox, spDirBox, spSrcBox;
    ChannelBox chBox;
    juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" }, abBtn { "A" }, abCopyBtn { "A>B" };
    juce::ToggleButton agBtn { "Auto Gain" };
    std::unique_ptr<ButtonAtt> agAtt;
    juce::ToggleButton onBtn { "On" }, soloBtn { "Solo" }, dynBtn { "Dynamic" }, spBtn { "SP" }, freeBtn { "Free SC detect" }, spFreeBtn { "SP Free SC" }, spTiltBtn { "Tilt" };
    juce::TextButton deleteBtn { "Delete" };
    juce::TextButton typeBtn, prevBtn { "<" }, nextBtn { ">" };   // barra de la banda: forma (menu de curvas), banda anterior/siguiente
    juce::ComboBox slopeBox;                                      // pendiente como menu (6, 12, 18... dB/oct), sin ruleta, como en Pro-Q
    ArrowToggle expandBtn;                                        // despliega/pliega el cajon de dinamica y SP
    bool drawerOpen = true;
    juce::Rectangle<int> barRect, drawerRect;                     // barra de la banda (bajo la grafica) y cajon (bajo la ventana base)
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> barCaptions;
    double logicalH = 614.0;                                      // alto logico de la ventana (614 + cajon desplegado)
    void applyWindowHeight();
    double desiredLogicalHeight() const;
    bool lastDynOn = false, lastSpOn = false; int lastBandForDrawer = -1;
    int slopeListType = -999; float slopeShown = -1.f; std::vector<float> slopeVals;
    void syncSlopeBox (int type);
    void showBandContextMenu (int b);
    void buildTypeMenu (juce::PopupMenu& m, int cur, int idOffset);
    juce::TextButton bandBtn;              // "Banda: N": desplegable en 3 columnas (4 columnas de 8)
    void showBandMenu();
    bool panelOpen = true;
    juce::Rectangle<int> panelRect;        // zona que ocupa el panel (vacia si no se ve)
    void showTypeMenu();
    void layoutPanel();
    juce::Label scWarn;
    std::unique_ptr<ComboAtt> typeAtt, scSrcAtt, dirAtt, chAtt, spDirAtt, spSrcAtt;
    std::unique_ptr<ButtonAtt> onAtt, soloAtt, dynAtt, freeAtt, spAtt, spFreeAtt, spTiltAtt, autoRelAtt, spAutoThrAtt, spAutoRelAtt;
    juce::TextButton autoRelBtn { "A" }, spAutoThrBtn { "A" }, spAutoRelBtn { "A" };   // A pequena junto a cada umbral/release automatico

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
    bool dragFreqLocked = false;
    double spectrumPeakNear (double f) const;    // frecuencia del pico del espectro cerca de f (1/3 de octava a cada lado)
    int hzMinSet = 20, hzMaxSet = 21000;       // rango de frecuencias de la gráfica (Ajustes)
    float fMinView() const;
    float fMaxView() const;
    uint32_t multiSel = 0;                       // bit b = banda b seleccionada
    bool marqueeActive = false, marqueeMoved = false, marqueeAdd = false;
    juce::Point<float> marqueeStart, marqueeNow;
    float dragStartY = 0.f, dragBoost0 = 0.f;   // BOOBTEC: arrastrar el nodo arriba/abajo mueve el control Boost (BOOB)
    bool dragSc = false; int dragScMode = 0; float dragScMx0 = 0.f; double dragScF1 = 100.0, dragScF2 = 1000.0; juce::String dragScF, dragScQid;
    bool meterOn = true; juce::TextButton meterBtn { "M" };
    // cache de curvas: se recalculan en el temporizador (y solo si la banda cambio), no en cada repintado
    struct CurveSig { titq::BandSettings live, still, full; double scL = 0, scS = 0, scF = 0; bool valid = false; };
    std::array<CurveSig, titq::kNumBands> curveSig;
    std::array<std::vector<float>, titq::kNumBands> magView, magGhost, magFull;   // dB por columna de la grafica
    std::array<bool, titq::kNumBands> magOn {};                                    // la banda tiene curva que dibujar
    std::vector<double> stepFreq;                                                  // frecuencia de cada columna
    std::vector<float> totalDb, totalGhostDb;                                      // curva total en vivo (con SP) y curva en reposo
    int cacheSteps = 0; double cacheFs = 0.0, cacheFMin = 0.0, cacheFMax = 0.0; float cacheW = 0.f;
    bool curveAtX (float x, float& yOut) const;                                    // y de la curva total en una x de la grafica
    bool curveHover (juce::Point<float> p, juce::Point<float>& snapped) const;     // el puntero esta cerca de la curva (se ve el circulito)
    bool hoverOn = false; juce::Point<float> hoverPt; int hoverNode = -1;
    juce::Image bgCache;
    float cacheRangeDb = -1.f; double cacheViewMin = 0.0, cacheViewMax = 0.0; int cacheLang = -1;
    juce::Path spLinePre, spFillPre, spLinePost, spFillPost;
    bool curveDirty = true;
    static bool isMouseButtonDownAnywhere() { return juce::Desktop::getInstance().getMainMouseSource().isDragging(); }
    int dragSpBand = -1; float dragSpY0 = 0.f, dragSpDepth0 = 0.f, dragSpW = 1.f;   // arrastre del rango (profundidad) del SP
    double spWeightAt (int b, int i, const titq::SpBand& sb, double f) const;
    int findSpCurve (juce::Point<float> p, float& weightOut, bool inside = false) const;
    int dragRangeBand = -1; float dragRangeY0 = 0.f, dragRange0 = 0.f;   // arrastre de la curva de rango dinamico
    std::unique_ptr<juce::TextEditor> rangeEdit;

    // analizador
    titspec::StereoSpectrum specPre, specPost; double specFs = 0;
    bool specFft = true;                         // FFT (curva) o barritas (RTA), como en TIT METER; se recuerda entre sesiones
    juce::TextButton specModeBtn { "FFT" };
    int tick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TitQEditor)
};
