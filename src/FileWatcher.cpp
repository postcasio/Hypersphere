#include "FileWatcher.h"

#include "Log.h"

namespace HS
{
    FileWatcher::UpdateListener::UpdateListener(FileWatcher* owner) : m_Owner(owner)
    {

    }

    void FileWatcher::UpdateListener::handleFileAction(efsw::WatchID /*watchid*/, const string& dir, const string& filename,
                                                       efsw::Action action, string oldFilename)
    {
        Log::Info("Watch event...");

        if (!m_Owner)
            return;

        FileWatcher::Event e;
        e.dir = dir;
        e.filename = filename;
        e.action = action;
        e.oldFilename = std::move(oldFilename);

        m_Owner->EnqueueEvent(std::move(e));
    }

    FileWatcher::FileWatcher(watchCallback callback)
        : m_Callback(std::move(callback))
    {
        m_Watcher = CreateUnique<efsw::FileWatcher>();
        m_Listener = CreateUnique<UpdateListener>(this);
    }

    FileWatcher::~FileWatcher() = default;

    Ref<FileWatcher> FileWatcher::Create(watchCallback callback)
    {
        return CreateRef<FileWatcher>(std::move(callback));
    }

    efsw::WatchID FileWatcher::AddWatch(const string& dir, bool recursive)
    {
        return m_Watcher->addWatch(dir, m_Listener.get(), recursive);
    }

    void FileWatcher::RemoveWatch(efsw::WatchID id)
    {
        m_Watcher->removeWatch(id);
    }

    void FileWatcher::StartWatching()
    {
        Log::Info("Started watching files...");
        m_Watcher->watch();
    }

    void FileWatcher::SetCallback(watchCallback callback)
    {
        m_Callback = std::move(callback);
    }

    void FileWatcher::EnqueueEvent(Event e)
    {
        std::scoped_lock lock(m_EventsMutex);
        m_Events.emplace_back(std::move(e));
    }

    void FileWatcher::ProcessEvents()
    {
        vector<Event> pending;
        {
            std::scoped_lock lock(m_EventsMutex);
            pending.swap(m_Events);
        }

        if (!m_Callback)
            return;

        for (const auto& e : pending)
        {
            m_Callback(e.dir, e.filename, e.action, e.oldFilename);
        }
    }
}
