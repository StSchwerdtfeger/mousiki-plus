// Playlist export with the audio files (playlist_export_run() in app_playlist.cpp plans it): the audio files are copied by one background worker,
// the progress shows in the playlist menu's status line, and the jobs that are not finished when Mousiki closes are kept in
// <cache>/export_jobs/jobs.json and go on at the next start. A file is copied to "<name>.part" and renamed when complete, so a copy that was cut
// off is never mistaken for a finished one; a file that is there with the size of its source is not copied again.
#include "app.h"
#include "app_dirs.h"
#include "app_internal.h"
#include "converter.h"
#include "durable_file.h"
#include "path_utf8.h"
#include "playlist_state.h"
#include "tiny_json.h"

#include <algorithm>
#include <fstream>
#include <chrono>
#include <sstream>
#include <thread>

namespace mousiki {

using namespace tinyjson;

namespace {

fs::path export_jobs_path() { return mousiki::app_dirs::cache() / "export_jobs" / "jobs.json"; }

enum class CopyResult { Done, Skipped, Failed, Stopped };

// Copies in 1 MiB pieces so that a stop request (Mousiki closing) is noticed within a moment, also in the middle of a big file.
CopyResult copy_one(const fs::path& src, const fs::path& dst, const StopToken& stop, std::string& why) {
    std::error_code ec;
    const auto want = fs::file_size(src, ec);
    if (ec) {
        why = "cannot read " + path_utf8(src);
        return CopyResult::Failed;
    }
    if (fs::exists(dst, ec) && fs::file_size(dst, ec) == want && !ec) return CopyResult::Skipped;   // complete from an earlier run
    fs::path part = dst;
    part += ".part";
    {
        std::ifstream in(src, std::ios::binary);
        std::ofstream out(part, std::ios::binary | std::ios::trunc);
        if (!in.is_open() || !out.is_open()) {
            why = "cannot copy " + path_utf8(src);
            return CopyResult::Failed;
        }
        std::vector<char> buf(1u << 20);
        while (in) {
            if (stop.stop_requested()) return CopyResult::Stopped;   // (the .part stays; the next run starts that file again)
            in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
            const std::streamsize got = in.gcount();
            if (got > 0) out.write(buf.data(), got);
            if (!out) {
                why = "cannot write " + path_utf8(dst) + " (disk full?)";
                return CopyResult::Failed;
            }
        }
    }
    durable_rename(part, dst, ec);
    if (ec) {
        why = "cannot finish " + path_utf8(dst);
        return CopyResult::Failed;
    }
    return CopyResult::Done;
}

// One lossless file to MP3 by the converter (its own ffmpeg thread; waited for here so a stop request ends it within a moment).
CopyResult convert_one(const fs::path& src, const fs::path& dst, int preset, const StopToken& stop, std::string& why) {
    std::error_code ec;
    if (fs::exists(dst, ec)) return CopyResult::Skipped;   // finished in an earlier run (the converter renames only a complete file)
    Converter conv;
    ConvertItem it;
    it.src = src;
    it.dst = dst;
    if (!conv.start({it}, preset, path_utf8(dst.parent_path()))) {
        why = "cannot convert " + path_utf8(src);
        return CopyResult::Failed;
    }
    while (conv.running()) {
        if (stop.stop_requested()) {
            conv.cancel();
            return CopyResult::Stopped;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    const ConvertProgress p = conv.snapshot();
    if (p.failed > 0 || !fs::exists(dst, ec)) {
        why = p.errors.empty() ? "cannot convert " + path_utf8(src) : p.errors.front();
        return CopyResult::Failed;
    }
    return CopyResult::Done;
}

}  // namespace

// What is left to do goes to jobs.json (or the file is removed when nothing is). Called with export_mutex_ held.
void App::export_jobs_save() const {
    const fs::path p = export_jobs_path();
    std::error_code ec;
    if (export_jobs_.empty()) {
        fs::remove(p, ec);
        return;
    }
    fs::create_directories(p.parent_path(), ec);
    Value root = Value::make_obj();
    root.set("version", Value::make_num(1));
    Value jobs = Value::make_arr();
    for (const ExportJob& j : export_jobs_) {
        Value v = Value::make_obj();
        v.set("name", Value::make_str(j.name));
        v.set("dir", Value::make_str(j.dir));
        Value files = Value::make_arr();
        for (const ExportFile& f : j.files) {
            Value o = Value::make_obj();
            o.set("src", Value::make_str(f.src));
            o.set("dst", Value::make_str(f.dst));
            if (f.preset >= 0) o.set("preset", Value::make_num(f.preset));
            files.arr.push_back(std::move(o));
        }
        v.set("files", files);
        jobs.arr.push_back(std::move(v));
    }
    root.set("jobs", jobs);
    fs::path tmp = p;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc | std::ios::binary);
        if (!out.is_open()) return;
        out << write(root);
    }
    durable_rename(tmp, p, ec);
}

// New jobs (from the export panel, or the ones found in jobs.json at the start) are queued; the worker is started when it is not running.
void App::export_enqueue(std::vector<ExportJob> jobs) {
    if (jobs.empty()) return;
    bool start = false;
    {
        std::lock_guard<std::mutex> lk(export_mutex_);
        if (!export_batch_active_) {
            export_total_ = export_done_ = export_failed_ = export_lists_ = 0;
            export_error_.clear();
            export_first_dir_ = jobs.front().dir;
        }
        export_batch_active_ = true;
        for (ExportJob& j : jobs) {
            export_total_ += static_cast<int>(j.files.size());
            ++export_lists_;
            export_jobs_.push_back(std::move(j));
        }
        export_jobs_save();
        if (!export_worker_running_) {
            export_worker_running_ = true;
            start = true;
        }
    }
    if (start) {
        if (!bg_.spawn("playlist export copy", std::function<void(const StopToken&)>([this](const StopToken& stop) { export_worker(stop); }))) {
            std::lock_guard<std::mutex> lk(export_mutex_);   // (the program is closing: the jobs stay in jobs.json)
            export_worker_running_ = false;
        }
    }
}

void App::export_worker(const StopToken& stop) {
    for (;;) {
        ExportJob job;
        {
            std::lock_guard<std::mutex> lk(export_mutex_);
            if (export_jobs_.empty() || stop.stop_requested()) {
                export_worker_running_ = false;
                return;
            }
            job = export_jobs_.front();
        }
        const fs::path dir = path_from_utf8(job.dir);
        std::error_code ec;
        fs::create_directories(dir, ec);
        for (const ExportFile& f : job.files) {
            if (stop.stop_requested()) {
                std::lock_guard<std::mutex> lk(export_mutex_);
                export_worker_running_ = false;
                return;   // the job stays in jobs.json: it goes on at the next start
            }
            {
                std::lock_guard<std::mutex> lk(export_mutex_);
                export_current_ = job.name;
            }
            std::string why;
            const CopyResult r = f.preset >= 0 ? convert_one(path_from_utf8(f.src), dir / path_from_utf8(f.dst), f.preset, stop, why)
                                               : copy_one(path_from_utf8(f.src), dir / path_from_utf8(f.dst), stop, why);
            std::lock_guard<std::mutex> lk(export_mutex_);
            if (r == CopyResult::Stopped) {
                export_worker_running_ = false;
                return;
            }
            ++export_done_;
            if (r == CopyResult::Failed) {
                ++export_failed_;
                export_error_ = why;
            }
        }
        std::lock_guard<std::mutex> lk(export_mutex_);
        if (!export_jobs_.empty()) export_jobs_.erase(export_jobs_.begin());
        export_jobs_save();
    }
}

std::string App::export_job_note() const {
    std::lock_guard<std::mutex> lk(export_mutex_);
    if (export_jobs_.empty()) return "";
    return std::to_string(export_done_) + "/" + std::to_string(export_total_) + " files done";
}

// Every frame. First time: jobs left over from the last run are loaded and go on. Then: the progress as the playlist menu's status line while the
// worker runs, and one line with the result when the last job is done.
void App::poll_export_job() {
    if (!export_resume_checked_) {
        export_resume_checked_ = true;
        std::vector<ExportJob> jobs;
        std::ifstream in(export_jobs_path(), std::ios::binary);
        if (in.is_open()) {
            std::ostringstream ss;
            ss << in.rdbuf();
            Value root;
            if (parse(ss.str(), root) && root.type == Type::Object) {
                if (auto* arr = root.find("jobs")) {
                    if (arr->type == Type::Array) {
                        for (const auto& item : arr->arr) {
                            if (item.type != Type::Object) continue;
                            ExportJob j;
                            if (auto* n = item.find("name")) j.name = n->as_string();
                            if (auto* d = item.find("dir")) j.dir = d->as_string();
                            if (auto* fl = item.find("files")) {
                                if (fl->type == Type::Array) {
                                    for (const auto& fo : fl->arr) {
                                        if (fo.type != Type::Object) continue;
                                        ExportFile f;
                                        if (auto* s = fo.find("src")) f.src = s->as_string();
                                        if (auto* d = fo.find("dst")) f.dst = d->as_string();
                                        if (auto* pr = fo.find("preset")) f.preset = static_cast<int>(pr->as_number());
                                        if (!f.src.empty() && !f.dst.empty()) j.files.push_back(std::move(f));
                                    }
                                }
                            }
                            if (!j.dir.empty() && !j.files.empty()) jobs.push_back(std::move(j));
                        }
                    }
                }
            }
        }
        if (!jobs.empty()) {
            int files = 0;
            for (const auto& j : jobs) files += static_cast<int>(j.files.size());
            export_enqueue(std::move(jobs));
            playlist_->status = "picking up the playlist export from last time again (" + std::to_string(files) + " files)";
            status_line_ = playlist_->status;
            log_event(playlist_->status);
        }
        return;
    }

    std::string line, result;
    {
        std::lock_guard<std::mutex> lk(export_mutex_);
        if (!export_batch_active_) return;
        if (export_worker_running_ || !export_jobs_.empty()) {
            if (export_worker_running_) {
                const int pct = export_total_ > 0 ? export_done_ * 100 / export_total_ : 0;
                line = "copying the audio files of \"" + export_current_ + "\": " + std::to_string(export_done_) + "/" + std::to_string(export_total_) + " (" +
                    std::to_string(pct) + " %) - goes on in the background, and after a restart";
            }
        } else {
            export_batch_active_ = false;
            result = "playlist export with files done: " + std::to_string(export_lists_) + " playlist" + (export_lists_ == 1 ? "" : "s") + ", " +
                std::to_string(export_total_ - export_failed_) + " file" + (export_total_ - export_failed_ == 1 ? "" : "s") + " in " + export_first_dir_ +
                (export_failed_ > 0 ? " (" + std::to_string(export_failed_) + " failed: " + export_error_ + ")" : "");
        }
    }
    if (!line.empty()) playlist_->status = line;
    if (!result.empty()) {
        playlist_->status = result;
        status_line_ = result;
        log_event(result);
    }
}

}  // namespace mousiki
