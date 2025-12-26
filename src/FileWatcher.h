#pragma once

#include "HS.h"
#include <efsw/efsw.hpp>
#include <mutex>

namespace HS
{
    class FileWatcher
    {
    public:
        using watchCallback = function<void(const string& dir, const string& filename, efsw::Action action, const string& oldFilename)>;

        struct Event
        {
            string dir;
            string filename;
            efsw::Action action{};
            string oldFilename;
        };

        class UpdateListener : public efsw::FileWatchListener
        {
        public:
            explicit UpdateListener(FileWatcher* owner);
            void handleFileAction(efsw::WatchID watchid, const string& dir,
                           const string& filename, efsw::Action action,
                           string oldFilename) override;
        private:
            FileWatcher* m_Owner = nullptr;
        };

        explicit FileWatcher(watchCallback callback);
        ~FileWatcher();

        static Ref<FileWatcher> Create(watchCallback callback);

        efsw::WatchID AddWatch(const string& dir, bool recursive);
        void RemoveWatch(efsw::WatchID id);
        void StartWatching();

        void SetCallback(watchCallback callback);

        // Call from the main thread to invoke the callback for any queued events.
        void ProcessEvents();

    private:
        void EnqueueEvent(Event e);

    private:
        Unique<efsw::FileWatcher> m_Watcher;
        Unique<UpdateListener> m_Listener;
        watchCallback m_Callback;

        std::mutex m_EventsMutex;
        vector<Event> m_Events;
    };
}