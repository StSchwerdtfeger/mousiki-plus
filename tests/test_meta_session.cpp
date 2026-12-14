// The meta data session file (meta_editor.h) remembers whether a fetch was running when Mousiki closed: App::meta_resume_fetch() goes on with the
// titles that are left on the fetch list at the next start.
#include <string>
#include <vector>

#include "meta_editor.h"
#include "test_framework.h"

using namespace mousiki;

TEST(meta_session_remembers_a_running_fetch) {
    mt::TempHome home;
    std::vector<MetaEditEntry> entries;
    const std::vector<std::string> list = {"/music/a.mp3", "/music/b.mp3"};

    save_meta_session(entries, list, 3u, true);
    std::vector<MetaEditEntry> got;
    std::vector<std::string> got_list;
    unsigned opts = 1u;
    bool active = false;
    CHECK(load_meta_session(got, got_list, opts, &active));
    CHECK(active);
    CHECK_EQ(got_list.size(), 2u);
    CHECK_EQ(opts, 3u);

    save_meta_session(entries, list, 3u, false);   // the fetch ended: nothing to go on with
    got_list.clear();
    active = true;
    CHECK(load_meta_session(got, got_list, opts, &active));
    CHECK(!active);
    CHECK_EQ(got_list.size(), 2u);

    got_list.clear();
    CHECK(load_meta_session(got, got_list, opts));   // (the old three-argument call still works)
    delete_meta_session();
}
