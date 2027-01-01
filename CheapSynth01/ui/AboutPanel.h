#pragma once

#include "IControl.h"
#include "AboutArtwork.h"
#include <algorithm>
#include <functional>
#include <string>
#include <utility>

namespace babab {
namespace ui = iplug::igraphics;

// Attach last so all pointer input stays on the panel until it closes.
class AboutPanel final : public ui::IControl {
    using Rect = ui::IRECT;
    using Color = ui::IColor;
    using Graphics = ui::IGraphics;
    using Title = std::function<void(Graphics&, const Rect&)>;
    enum class Action { close, website, github, inactive };

   public:
    struct Product {
        const char* name;
        const char* slug;
        const char* font;
        Color accent;
    };

    AboutPanel(const Rect& bounds, Product product, Title title = {})
        : IControl(bounds),
          mProduct(product),
          mTitle(std::move(title)),
          mWebsite(std::string("https://yasuyuki-baba.github.io/") + product.slug + "/"),
          mRepository(std::string("https://github.com/yasuyuki-baba/") + product.slug) {
        Hide(true);
    }

    void OnResize() override {
        if (GetUI())
            mRECT = mTargetRECT = GetUI()->GetBounds();
    }

    void Open() {
        mHover = mFocus = Action::inactive;
        mLinkFallback = Action::inactive;
        Hide(false);
    }

    void Close() {
        GetUI()->SetMouseCursor();
        Hide(true);
        GetUI()->SetAllControlsDirty();
    }

    void Draw(Graphics& g) override {
        g.FillRect({166, 6, 9, 15}, mRECT);
        // Keep the panel legible when a host scales down the whole editor.
        const float zoom = Zoom();
        g.PathTransformSave();
        g.PathTransformTranslate(mRECT.MW(), mRECT.MH());
        g.PathTransformScale(zoom, zoom);
        g.PathTransformTranslate(-mRECT.MW(), -mRECT.MH());
        const Rect box = Panel();
        const auto left = box.L + 30.f;
        const auto top = box.T;
        const Color ink{255, 242, 245, 249};
        const Color muted{255, 181, 192, 204};
        const Color border{255, 78, 89, 102};
        const auto accent = mProduct.accent;

        g.FillRoundRect({255, 30, 35, 43}, box, 12.f);
        g.DrawRoundRect(border, box, 12.f);
        const Rect title(left, top + 35, left + 248, top + 87);
        if (mTitle)
            mTitle(g, title);
        else
            g.DrawText(Text(32, ink), mProduct.name, title);

        Rect measured;
        const auto version = Text(16, accent);
        if (g.MeasureText(version, mVersion.c_str(), measured) <= 260.f)
            g.DrawText(version, mVersion.c_str(), {left, top + 91, left + 260, top + 116});
        else {
            // A development build can include a date and a full Git suffix.
            g.DrawText(Text(14, accent), "Version " PLUG_VERSION_STR,
                       {left, top + 87, left + 260, top + 107});
            g.DrawText(Text(14, muted), Format(), {left, top + 107, left + 260, top + 127});
        }
        DrawMark(g, box);
        g.DrawLine(border, left, top + 139, box.R - 30, top + 139);
        const auto row = [&](float y) { return Rect(left, top + y, box.R - 30, top + y + 22); };
        g.DrawText(Text(16, ink), "Yasuyuki Baba  /  " PLUG_MFR, row(154));
        g.DrawText(Text(14, muted), PLUG_COPYRIGHT_STR "   /   Built with iPlug2", row(178));
        if (Credit())
            g.DrawText(Text(14, muted), Credit(), row(217));

        const auto close = Button(Action::close);
        const auto cross = Highlight(Action::close) ? accent : muted;
        if (mFocus == Action::close)
            g.DrawRoundRect(accent, close.GetPadded(-4), 5);
        const float x = close.MW(), y = close.MH();
        g.DrawLine(cross, x - 6, y - 6, x + 6, y + 6, nullptr, 1.8f);
        g.DrawLine(cross, x - 6, y + 6, x + 6, y - 6, nullptr, 1.8f);
        for (const auto action : {Action::website, Action::github}) {
            const auto r = Button(action);
            const bool hot = Highlight(action);
            g.FillRoundRect({255, 42, 50, 61}, r, 6);
            g.DrawRoundRect(hot ? accent : border, r, 6);
            const bool site = action == Action::website;
            // Some extension hosts silently decline to open external URLs.
#ifndef OS_IOS
            if (action == mLinkFallback)
#endif
            {
                const char* address =
                    (site ? mWebsite : mRepository).c_str() + sizeof("https://") - 1;
                g.DrawText(ui::IText(12, hot ? accent : ink, mProduct.font), address, r);
                continue;
            }
            const char* caption = site ? "Product website" : "GitHub";
            g.DrawText(ui::IText(15, hot ? accent : ink, mProduct.font), caption,
                       r.GetReducedFromRight(14));
            const float ax = r.R - 24, ay = r.MH() - 4;
            g.DrawLine(accent, ax - 8, ay + 8, ax, ay, nullptr, 1.5f);
            g.DrawLine(accent, ax - 7, ay, ax, ay, nullptr, 1.5f);
            g.DrawLine(accent, ax, ay, ax, ay + 7, nullptr, 1.5f);
        }
        g.PathTransformRestore();
    }

    void OnMouseDown(float x, float y, const ui::IMouseMod& mod) override {
        if (mod.L)
            Activate(Hit(x, y, Action::close));
    }

    void OnMouseOver(float x, float y, const ui::IMouseMod& mod) override {
        IControl::OnMouseOver(x, y, mod);
        const auto action = Hit(x, y);
        if (action == mHover)
            return;
        mHover = action;
        if (action == Action::inactive)
            GetUI()->SetMouseCursor();
        else
            GetUI()->SetMouseCursor(ui::ECursor::HAND);
        SetDirty(false);
    }

    void OnMouseOut() override {
        mHover = Action::inactive;
        GetUI()->SetMouseCursor();
        IControl::OnMouseOut();
    }

    bool OnKeyDown(float, float, const iplug::IKeyPress& key) override {
        if (key.VK == iplug::kVK_ESCAPE)
            Close();
        else if (key.VK == iplug::kVK_TAB) {
            const int current =
                mFocus == Action::inactive ? (key.S ? 0 : 2) : static_cast<int>(mFocus);
            mFocus = static_cast<Action>((current + (key.S ? 2 : 1)) % 3);
            SetDirty(false);
        } else if (key.VK == iplug::kVK_RETURN || key.VK == iplug::kVK_SPACE) {
            Activate(mFocus == Action::inactive ? Action::close : mFocus);
        }
        return true;
    }

   private:
    static const char* Format() {
#if defined(VST3_API) || defined(VST3C_API)
        return "VST\xc2\xae 3";
#elif defined(CLAP_API)
        return "CLAP";
#elif defined(AUv3_API)
        return "Audio Unit v3";
#elif defined(AU_API)
        return "Audio Unit v2";
#else
        return "Standalone";
#endif
    }

    static const char* Credit() {
#if defined(VST3_API) || defined(VST3C_API)
        return "VST is a registered trademark of Steinberg Media Technologies GmbH.";
#elif defined(AU_API) || defined(AUv3_API)
        return "The Audio Units logo is a trademark of Apple Computer, Inc.";
#else
        return nullptr;
#endif
    }

    void DrawMark(Graphics& g, const Rect& box) {
#if defined(CLAP_API)
        if (!mMark.IsValid())
            mMark = g.LoadSVG("babab-clap.svg", artwork::logo, sizeof(artwork::logo));
        if (mMark.IsValid() && mMark.W() > 0 && mMark.H() > 0) {
            const Rect frame(box.R - 177, box.T + 22, box.R - 77, box.T + 122);
            g.FillRoundRect(ui::COLOR_WHITE, frame, 6);
            g.DrawSVG(mMark, frame.GetCentredInside(90.f, 90.f * mMark.H() / mMark.W()));
        }
#elif defined(VST3_API) || defined(VST3C_API) || defined(AU_API) || defined(AUv3_API)
#if defined(AU_API) || defined(AUv3_API)
        constexpr auto name = "babab-audio-units.png";
        constexpr float width = 84.f;
#else
        constexpr auto name = "babab-vst-compatible.png";
        constexpr float width = 120.f;
#endif
        // Keep the original pixels in the editor's NanoVG cache even on HiDPI screens.
        if (!mMark.IsValid())
            mMark = g.LoadBitmap(name, artwork::logo, sizeof(artwork::logo), 1, false, 1);
        if (mMark.IsValid() && mMark.W() > 0 && mMark.H() > 0) {
            const Rect frame(box.R - 187, box.T + 12, box.R - 67, box.T + 132);
            g.DrawFittedBitmap(mMark, frame.GetCentredInside(width, width * mMark.H() / mMark.W()));
        }
#else
        (void)g;
        (void)box;
#endif
    }

    ui::IText Text(float size, Color color) const {
        return {size, color, mProduct.font, ui::EAlign::Near};
    }
    Rect Panel() const {
        return mRECT.GetCentredInside(504, 304);
    }
    Rect Button(Action action) const {
        const auto box = Panel();
        if (action == Action::close)
            return {box.R - 46, box.T + 4, box.R - 4, box.T + 46};
        const float left = box.L + (action == Action::website ? 30.f : 258.f);
        return {left, box.B - 54, left + 216, box.B - 18};
    }

    bool Highlight(Action action) const {
        return mHover == action || mFocus == action;
    }
    float Zoom() const {
        const float desired = std::max(1.f, .85f / GetUI()->GetDrawScale());
        return std::min({desired, mRECT.W() / 524.f, mRECT.H() / 324.f});
    }

    Action Hit(float x, float y, Action outside = Action::inactive) const {
        const float zoom = Zoom();
        x = mRECT.MW() + (x - mRECT.MW()) / zoom;
        y = mRECT.MH() + (y - mRECT.MH()) / zoom;
        if (!Panel().Contains(x, y))
            return outside;
        for (const auto action : {Action::close, Action::website, Action::github})
            if (Button(action).Contains(x, y))
                return action;
        return Action::inactive;
    }

    void Activate(Action action) {
        if (action == Action::inactive)
            return;
        if (action == Action::close)
            return Close();
        const auto& url = action == Action::website ? mWebsite : mRepository;
        if (!GetUI()->OpenURL(url.c_str())) {
            mLinkFallback = action;
            SetDirty(false);
        }
    }

    Product mProduct;
    Title mTitle;
    const std::string mWebsite, mRepository;
    const std::string mVersion = std::string("Version ") + PLUG_VERSION_STR + "   /   " + Format();
    Action mLinkFallback = Action::inactive;
    Action mHover = Action::inactive, mFocus = Action::inactive;
#if defined(CLAP_API)
    ui::ISVG mMark{nullptr};
#else
    ui::IBitmap mMark;
#endif
};
}  // namespace babab
