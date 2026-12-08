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
        void render(fallout::Rect* rect);

        namespace ui {
            void process_event(void *event);
            void render();

            bool want_capture_mouse();
            bool want_capture_keyboard();
        }
    }
#else
    namespace overlay {
        inline void update() {};
        inline void toggle() {};
        inline void render(fallout::Rect *rect) {};

        namespace ui {
            inline void process_event(void *event) {};
            inline void render() {};

            inline bool want_capture_mouse() { return false; };
            inline bool want_capture_keyboard() { return false; };
        }
    } // namespace overlay

#endif
}

