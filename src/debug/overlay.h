#pragma once

namespace fallout {
	struct Rect;
}

namespace ck::debug {
#ifdef CK_EDITOR_BUILD
    constexpr bool tools_enabled = true;
    bool enabled();
#else
    constexpr bool tools_enabled = false;
    inline bool enabled() { return false; };
#endif

#ifdef CK_EDITOR_BUILD
    namespace overlay {
        void update();
        void toggle();
        void render(fallout::Rect *rect);

        namespace ui {
            void initialize();
            void shutdown();
        } // namespace ui
    }
#else
    namespace overlay {
        inline void update() {};
        inline void toggle() {};
        inline void render(fallout::Rect *rect) {};

        namespace ui {
            inline void initialize() {};
            inline void shutdown();
        }
    }

#endif
}

