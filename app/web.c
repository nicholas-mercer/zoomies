/* SPDX-License-Identifier: GPL-3.0-only */
/* For the website only (app.h APP_WEB; the FM-1's build never sees it): what is in a creation file, asked of the same code
 * that opens one on the FM-1, so no page has its own idea of the format. It plays nothing and changes nothing.
 * The file's bytes go in zoomies_look_at(), then zoomies_look(n) says SAVE_OK or why not, then the rest say what it is */
static uint8_t look_buf[sizeof file_buf];
static creation_t look;

__attribute__((used, visibility("default"))) uint8_t *zoomies_look_at(void) { return look_buf; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_room(void) { return sizeof look_buf; }
__attribute__((used, visibility("default"))) int zoomies_look(uint32_t n)
{
    return n > sizeof look_buf ? SAVE_FOREIGN : file_read(look_buf, n, &look);
}
__attribute__((used, visibility("default"))) const char *zoomies_look_name(void) { return title(&look); }
__attribute__((used, visibility("default"))) const char *zoomies_look_vibe(void) { return VIBES[look.vibe % NVIBES].name; }
__attribute__((used, visibility("default"))) const char *zoomies_look_key(void) { return KEY_NAME[look.key % 12u]; }
__attribute__((used, visibility("default"))) const char *zoomies_look_mood(void) { return MOOD_NAME[look.mood % NMOODS]; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_caught(void) { return look.ph.caught; }
__attribute__((used, visibility("default"))) uint32_t zoomies_look_bpm(void) { return (look.bpm10 + 5u) / 10u; }
/* which band plays it (music.h ENGINE_*): an FM-1 says how many of them it has (load.h "What plays") */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_engine(void) { return look.ph.engine; }
/* its vibe has another sound or manner in a new tune by now. (A loop is the first look, always: that is the engine's to say) */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_earlier(void) { return profile(look.look, look.vibe) != profile(LOOK_NOW, look.vibe); }
/* caught, but given to the song: the notes stay, and who plays them comes and goes */
__attribute__((used, visibility("default"))) uint32_t zoomies_look_song(void) { return look.ph.caught && look.ph.song && !look.ph.held; }
