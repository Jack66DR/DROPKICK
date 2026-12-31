#include "MannersMenu.h"

namespace manners
{
static constexpr float kColW = 340.0f, kPad = 12.0f, kTop = 130.0f;

MenuCard::MenuCard (Presets& p, Hooks h) : presets (p), hooks (std::move (h))
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    setTitle ("Menu");

    nameField.setMultiLine (false);
    nameField.setFont (sans (18.0f, Weight::semibold));
    nameField.setJustification (juce::Justification::centredLeft);
    nameField.setInputRestrictions (40);
    nameField.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    nameField.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    nameField.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    nameField.setColour (juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
    nameField.setIndents (2, 0);
    nameField.onReturnKey = [this] { doSave(); };
    nameField.onEscapeKey = [this] { show (Page::main); };
    addChildComponent (nameField);
}

void MenuCard::open()
{
    if (auto* f = findParentComponentOfClass<Face>())
    {
        setBounds (f->getLocalBounds());
        faceW = (float) f->getWidth();
        nameField.setColour (juce::TextEditor::textColourId, col::cream);
        nameField.setColour (juce::TextEditor::highlightColourId, col::amber.withAlpha (0.35f));
        nameField.setColour (juce::TextEditor::highlightedTextColourId, col::cream);
        nameField.setColour (juce::CaretComponent::caretColourId, col::amber);
        nameField.applyColourToAllText (col::cream);
        nameField.applyFontToAllText (sans (18.0f, Weight::semibold));
    }
    flash.clear();
    show (Page::main);
    setVisible (true);
    toFront (true);
    grabKeyboardFocus();
}

void MenuCard::close()
{
    nameField.setVisible (false);
    setVisible (false);
}

MenuCard::Item& MenuCard::add (Item::Kind k, const juce::String& t, std::function<void()> act, int col)
{
    Item it;
    it.kind = k;
    it.text = t;
    it.act = std::move (act);
    it.col = col;
    items.push_back (std::move (it));
    return items.back();
}

void MenuCard::show (Page p)
{
    page = p;
    items.clear();
    hover = -1;
    nameField.setVisible (false);
    auto& ps = presets;
    auto& ud = presets.undo;

    if (p == Page::main)
    {
        add (Item::header, "PRESET   " + ps.currentName().toUpperCase());
        add (Item::action, "LOAD PRESET", [this] { show (Page::load); }).more = true;
        add (Item::action, "SAVE PRESET", [this] { show (Page::save); }).more = true;
        add (Item::action, "PREVIOUS PRESET", [this, &ps] { ps.step (-1); show (Page::main); });
        add (Item::action, "NEXT PRESET", [this, &ps] { ps.step (1); show (Page::main); });
        add (Item::separator);
        add (Item::header, "EDIT");
        auto& u = add (Item::action, "UNDO", [this, &ud] { ud.undo(); show (Page::main); });
        u.enabled = ud.canUndo();
        u.right = ud.getUndoDescription().toUpperCase();
        auto& r = add (Item::action, "REDO", [this, &ud] { ud.redo(); show (Page::main); });
        r.enabled = ud.canRedo();
        r.right = ud.getRedoDescription().toUpperCase();
        add (Item::action, "COPY SETTINGS", [this, &ps] { ps.copyToClipboard(); close(); });
        add (Item::action, "PASTE SETTINGS", [this, &ps]
        {
            if (ps.pasteFromClipboard()) close();
            else { flash = "NOTHING FROM " + ps.plugin() + " ON THE CLIPBOARD"; show (Page::main); }
        });
        add (Item::action, "INIT", [this, &ps] { ps.init(); close(); });
        add (Item::action, "RANDOMISE", [this, &ps] { ps.randomise(); show (Page::main); });
        add (Item::separator);
        auto& sz = add (Item::action, "WINDOW SIZE", [this] { show (Page::size); });
        sz.more = true;
        if (hooks.scale)
            sz.right = juce::String (juce::roundToInt (hooks.scale() * 100.0f)) + " %";
        add (Item::separator);
        add (Item::note, hooks.about);
    }
    else if (p == Page::load)
    {
        add (Item::header, "FACTORY", {}, 0);
        const auto current = ps.currentName();
        for (int i = 0; i < (int) ps.factory().size(); ++i)
        {
            auto& it = add (Item::action, ps.factory()[(size_t) i].name.toUpperCase(), [this, &ps, i] { ps.loadFactory (i); show (Page::load); }, 0);
            it.ticked = ps.factory()[(size_t) i].name == current;
        }
        add (Item::separator, {}, {}, 0);
        add (Item::action, "LOAD FROM FILE...", [this, &ps]
        {
            chooser = std::make_unique<juce::FileChooser> ("Load a " + ps.plugin() + " preset", ps.folder(), "*.manners");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [this, &ps] (const juce::FileChooser& fc)
                                  {
                                      const auto f = fc.getResult();
                                      if (f.existsAsFile() && ! ps.loadFile (f))
                                      {
                                          flash = "THAT FILE ISN'T A " + ps.plugin() + " PRESET";
                                          if (isVisible()) show (Page::load);
                                      }
                                  });
        }, 0);
        add (Item::action, "SHOW PRESET FOLDER", [&ps]
        {
            const auto dir = ps.folder();
            dir.createDirectory();
            dir.startAsProcess();
        }, 0);
        add (Item::action, "BACK", [this] { show (Page::main); }, 0).back = true;

        add (Item::header, "YOURS", {}, 1);
        const auto files = ps.userPresets();
        if (files.isEmpty())
            add (Item::note, "NOTHING SAVED YET", {}, 1);
        const int shown = juce::jmin (files.size(), 14);
        for (int i = 0; i < shown; ++i)
        {
            const auto f = files[i];
            auto& it = add (Item::action, f.getFileNameWithoutExtension().toUpperCase(), [this, &ps, f] { ps.loadFile (f); show (Page::load); }, 1);
            it.ticked = f.getFileNameWithoutExtension().equalsIgnoreCase (current);
        }
        if (files.size() > shown)
            add (Item::note, juce::String (files.size() - shown) + " MORE: LOAD FROM FILE", {}, 1);
    }
    else if (p == Page::save)
    {
        add (Item::header, "SAVE PRESET AS");
        add (Item::field);
        add (Item::action, "SAVE", [this] { doSave(); });
        add (Item::action, "BACK", [this] { show (Page::main); }).back = true;
        auto n = ps.currentName();
        if (n == "INIT" || n == "RANDOMISED")
            n.clear();
        nameField.setText (n, false);
    }
    else if (p == Page::size)
    {
        add (Item::header, "WINDOW SIZE");
        for (float s : { 0.75f, 1.0f, 1.25f, 1.5f })
        {
            auto& it = add (Item::action, juce::String (juce::roundToInt (s * 100.0f)) + " %", [this, s]
            {
                if (hooks.setScale) hooks.setScale (s);
                show (Page::size);
            });
            it.ticked = hooks.scale && std::abs (hooks.scale() - s) < 0.02f;
        }
        add (Item::separator);
        add (Item::action, "BACK", [this] { show (Page::main); }).back = true;
    }

    layout();
    repaint();
}

void MenuCard::doSave()
{
    if (presets.save (nameField.getText()))
        close();
    else
    {
        flash = "COULDN'T SAVE THAT NAME";
        show (Page::save);
    }
}

void MenuCard::layout()
{
    int cols = 1;
    for (auto& it : items)
        cols = juce::jmax (cols, it.col + 1);
    const float right = faceW - 38.0f;
    const float x0 = right - kColW * (float) cols;
    const float top = kTop + (float) kPanelHead + kPad + (flash.isNotEmpty() ? 30.0f : 0.0f);
    float bottom = top;

    auto height = [this] (const Item& it)
    {
        return it.kind == Item::header ? 34.0f : it.kind == Item::separator ? 14.0f : it.kind == Item::note ? 30.0f
             : it.kind == Item::field ? 52.0f : page == Page::load ? 32.0f : 36.0f;
    };
    // on a short face the rows close up, so the last ones (WINDOW SIZE) do not fall off the bottom
    float tallest = 1.0f;
    for (int c = 0; c < cols; ++c)
    {
        float t = 0.0f;
        for (auto& it : items)
            if (it.col == c) t += height (it);
        tallest = juce::jmax (tallest, t);
    }
    const float squeeze = getHeight() > 0 ? juce::jlimit (0.6f, 1.0f, ((float) getHeight() - 14.0f - kPad - top) / tallest) : 1.0f;

    for (int c = 0; c < cols; ++c)
    {
        float y = top;
        for (auto& it : items)
        {
            if (it.col != c)
                continue;
            const float h = it.kind == Item::field ? height (it) : height (it) * squeeze;
            it.bounds = { x0 + kColW * (float) c, y, kColW, h };
            y += h;
        }
        bottom = juce::jmax (bottom, y);
    }
    card = { x0, kTop, kColW * (float) cols, bottom + kPad - kTop };

    for (auto& it : items)
        if (it.kind == Item::field)
        {
            nameField.setBounds (it.bounds.reduced (24.0f, 9.0f).toNearestInt());
            nameField.setVisible (true);
            nameField.grabKeyboardFocus();
            nameField.selectAll();
        }
}

void MenuCard::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.45f));
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 22, { 0, 8 }).drawForRectangle (g, card.toNearestInt());

    const char* titles[] = { "MENU", "LOAD PRESET", "SAVE PRESET", "WINDOW SIZE" };
    panelFrame (g, card.toNearestInt(), titles[(int) page], page == Page::main ? presets.plugin() : juce::String());

    if (flash.isNotEmpty())
        caption (g, flash, { card.getX() + 24.0f, kTop + (float) kPanelHead + 6.0f, card.getWidth() - 40.0f, 24.0f },
                 juce::Justification::centredLeft, sans (12.5f, Weight::semibold), col::amber);

    for (size_t i = 0; i < items.size(); ++i)
    {
        const auto& it = items[i];
        const auto b = it.bounds;
        const float cy = b.getCentreY();
        switch (it.kind)
        {
            case Item::header:
                caption (g, it.text, b.withTrimmedLeft (24.0f).withTrimmedTop (8.0f), juce::Justification::centredLeft,
                         sans (11.5f, Weight::semibold).withExtraKerningFactor (0.12f), col::chalkDim);
                break;
            case Item::separator:
                g.setColour (col::chalk.withAlpha (0.14f));
                g.fillRect (b.getX() + 18.0f, cy - 0.5f, b.getWidth() - 36.0f, 1.0f);
                break;
            case Item::note:
                caption (g, it.text, b.withTrimmedLeft (24.0f), juce::Justification::centredLeft, sans (12.5f), col::chalkDim);
                break;
            case Item::field:
            {
                const auto f = b.reduced (18.0f, 7.0f);
                g.setColour (juce::Colour (0xff23251f));
                g.fillRoundedRectangle (f, 6.0f);
                g.setColour (col::panelEdge);
                g.drawRoundedRectangle (f.reduced (0.5f), 6.0f, 1.0f);
                break;
            }
            case Item::action:
            {
                const float alpha = it.enabled ? 1.0f : 0.35f;
                if ((int) i == hover && it.enabled)
                {
                    g.setColour (col::amber.withAlpha (0.16f));
                    g.fillRoundedRectangle (b.reduced (8.0f, 2.0f), 5.0f);
                    g.setColour (col::amber);
                    g.fillRoundedRectangle (b.getX() + 8.0f, b.getY() + 6.0f, 3.0f, b.getHeight() - 12.0f, 1.5f);
                }
                float tx = b.getX() + 26.0f;
                if (it.back)
                {
                    juce::Path p;
                    p.startNewSubPath (tx + 5.0f, cy - 5.0f);
                    p.lineTo (tx, cy);
                    p.lineTo (tx + 5.0f, cy + 5.0f);
                    g.setColour (col::chalk.withAlpha (alpha));
                    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    tx += 16.0f;
                }
                if (it.ticked)
                {
                    g.setColour (col::amber);
                    g.fillRoundedRectangle (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ b.getX() + 17.0f, cy }), 1.5f);
                }
                caption (g, it.text, { tx, b.getY(), b.getWidth() - 60.0f, b.getHeight() }, juce::Justification::centredLeft,
                         sans (page == Page::load ? 13.5f : 14.5f, Weight::semibold).withExtraKerningFactor (0.04f),
                         col::chalk.withAlpha (alpha));
                if (it.right.isNotEmpty())
                    caption (g, it.right, { b.getRight() - (it.more ? 44.0f : 24.0f) - 170.0f, b.getY(), 170.0f, b.getHeight() },
                             juce::Justification::centredRight, sans (12.0f), col::chalkDim.withAlpha (alpha));
                if (it.more)
                {
                    const float x = b.getRight() - 26.0f;
                    juce::Path p;
                    p.startNewSubPath (x - 4.0f, cy - 5.0f);
                    p.lineTo (x, cy);
                    p.lineTo (x - 4.0f, cy + 5.0f);
                    g.setColour (col::chalk.withAlpha (alpha));
                    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
                break;
            }
        }
    }
}

void MenuCard::mouseMove (const juce::MouseEvent& e)
{
    int h = -1;
    for (size_t i = 0; i < items.size(); ++i)
        if (items[i].kind == Item::action && items[i].bounds.contains (e.position))
            h = (int) i;
    if (h != hover)
    {
        hover = h;
        repaint();
    }
}

void MenuCard::mouseUp (const juce::MouseEvent& e)
{
    if (! card.contains (e.position))
    {
        close();
        return;
    }
    for (auto& it : items)
        if (it.kind == Item::action && it.enabled && it.bounds.contains (e.position) && it.act)
        {
            flash.clear();
            auto act = it.act;   // the action may rebuild the item list
            act();
            return;
        }
}

bool MenuCard::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        if (page == Page::main) close();
        else show (Page::main);
        return true;
    }
    return false;
}
}
