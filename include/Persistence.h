#pragma once
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>
#include <limits>
#include "SocialNetwork.h"

// Length-prefixed strings preserve spaces, quotes and embedded newlines.
// Undo history is session-only.
class Persistence {
    static constexpr int MAX_RECORDS = 100000;
    static constexpr std::uintmax_t MAX_BYTES = 32 * 1024 * 1024;
    static void require(bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
    }
    template<class T> static T number(std::istream& in) {
        T value{};
        require(static_cast<bool>(in >> value), "Invalid/truncated numeric field");
        require(in.get() == '\n', "Invalid field delimiter");
        return value;
    }
    static int count(std::istream& in) {
        int n = number<int>(in);
        require(n >= 0 && n <= MAX_RECORDS, "Record count outside supported limit");
        return n;
    }
    static void stringOut(std::ostream& out, const std::string& value) {
        out << value.size() << '\n';
        out.write(value.data(), static_cast<std::streamsize>(value.size()));
        out << '\n';
    }
    static std::string stringIn(std::istream& in) {
        int n = count(in);
        require(n <= 10000, "Text field too large");
        std::string value(static_cast<std::size_t>(n), '\0');
        in.read(value.data(), n);
        require(static_cast<bool>(in) && in.get() == '\n', "Truncated text field");
        return value;
    }
    static time_t timestamp(std::istream& in) {
        long long n = number<long long>(in);
        require(n >= 0 && static_cast<unsigned long long>(n) <=
            static_cast<unsigned long long>(std::numeric_limits<time_t>::max()), "Invalid timestamp");
        return static_cast<time_t>(n);
    }
    static void write(std::ostream& out, const SocialNetwork& s) {
        out << "SOCIALLINK 1\n" << std::setprecision(17);
        const Graph& g = s.graph;
        out << g.nextID << '\n' << g.users.size() << '\n';
        for (const User& u : g.users) {
            out << u.userID << '\n'; stringOut(out, u.name);
            out << u.age << '\n' << u.activityScore << '\n'
                << static_cast<int>(u.status) << '\n' << u.interests.size() << '\n';
            for (const auto& interest : u.interests) stringOut(out, interest);
        }
        int edges = 0;
        for (const auto& a : g.adj) edges += a.edges.size();
        out << edges << '\n';
        for (const auto& a : g.adj)
            for (auto* e = a.edges.getHead(); e; e = e->next)
                out << a.userID << '\n' << e->data.to << '\n'
                    << e->data.interactions << '\n' << e->data.messages << '\n';
        out << s.msgSystem.nextMessageID << '\n' << s.msgSystem.allMessages.size() << '\n';
        for (const Message& m : s.msgSystem.allMessages) {
            out << m.messageID << '\n' << m.fromID << '\n' << m.toID << '\n'
                << m.timestamp << '\n' << m.unread << '\n';
            stringOut(out, m.content);
        }
        out << s.feed.nextPostID << '\n' << s.feed.nextCommentID << '\n' << s.feed.allPosts.size() << '\n';
        for (const Post& p : s.feed.allPosts) {
            out << p.postID << '\n' << p.authorID << '\n' << p.timestamp << '\n';
            stringOut(out, p.content);
            out << p.likedBy.size() << '\n';
            for (int id : p.likedBy) out << id << '\n';
            out << p.comments.size() << '\n';
            for (const auto& c : p.comments) {
                out << c.commentID << '\n' << c.userID << '\n' << c.timestamp << '\n';
                stringOut(out, c.content);
            }
        }
        out << "END\n";
    }
    static void read(std::istream& in, SocialNetwork& s) {
        std::string header; std::getline(in, header);
        require(header == "SOCIALLINK 1", "Unsupported file version/header");
        Graph& g = s.graph;
        g.nextID = number<int>(in);
        int n = count(in), maxUser = 0;
        for (int i = 0; i < n; ++i) {
            User u; u.userID = number<int>(in); u.name = stringIn(in);
            u.age = number<int>(in); u.activityScore = number<double>(in);
            int status = number<int>(in);
            require(u.userID > maxUser && Validation::profile(u.name, u.age) &&
                std::isfinite(u.activityScore) && u.activityScore >= 0 && (status == 0 || status == 1), "Invalid user record");
            maxUser = u.userID; u.status = static_cast<UserStatus>(status);
            int interests = count(in);
            for (int j = 0; j < interests; ++j) {
                std::string value = stringIn(in);
                require(Validation::text(value, 100) && !u.interests.contains(value), "Invalid/duplicate interest");
                u.interests.push_back(value);
            }
            g.users.push_back(u); g.adj.push_back(AdjEntry(u.userID));
            s.msgSystem.registerUser(u.userID);
        }
        require(g.nextID > maxUser, "Invalid next user ID");
        n = count(in);
        for (int i = 0; i < n; ++i) {
            int from = number<int>(in), to = number<int>(in);
            int interactions = number<int>(in), messages = number<int>(in);
            require(g.addFriendship(from, to, interactions, messages), "Invalid/duplicate friendship");
        }
        s.msgSystem.nextMessageID = number<int>(in);
        n = count(in); int maxMessage = 0;
        for (int i = 0; i < n; ++i) {
            Message m; m.messageID = number<int>(in); m.fromID = number<int>(in); m.toID = number<int>(in);
            m.timestamp = timestamp(in); int unread = number<int>(in); m.content = stringIn(in);
            require(m.messageID > maxMessage && g.userExists(m.fromID) && g.userExists(m.toID) &&
                (unread == 0 || unread == 1) && Validation::text(m.content), "Invalid message record");
            maxMessage = m.messageID; m.unread = unread != 0;
            s.msgSystem.allMessages.push_back(m);
            if (m.unread) s.msgSystem.inboxes[s.msgSystem.findInboxIndex(m.toID)].inbox.enqueue(m);
        }
        require(s.msgSystem.nextMessageID > maxMessage, "Invalid next message ID");
        s.feed.nextPostID = number<int>(in); s.feed.nextCommentID = number<int>(in);
        n = count(in); int maxPost = 0, maxComment = 0;
        MyVector<int> commentIDs;
        for (int i = 0; i < n; ++i) {
            Post p; p.postID = number<int>(in); p.authorID = number<int>(in);
            p.timestamp = timestamp(in); p.content = stringIn(in);
            require(p.postID > maxPost && g.userExists(p.authorID) && Validation::text(p.content), "Invalid post record");
            maxPost = p.postID;
            int likes = count(in);
            for (int j = 0; j < likes; ++j) {
                int uid = number<int>(in);
                require(g.userExists(uid) && !p.likedBy.contains(uid), "Invalid/duplicate post like");
                p.likedBy.push_back(uid);
            }
            p.likes = likes;
            int comments = count(in);
            for (int j = 0; j < comments; ++j) {
                Post::Comment c; c.commentID = number<int>(in); c.userID = number<int>(in);
                c.timestamp = timestamp(in); c.content = stringIn(in);
                require(c.commentID > 0 && !commentIDs.contains(c.commentID) && g.userExists(c.userID) &&
                    Validation::text(c.content), "Invalid/duplicate comment");
                commentIDs.push_back(c.commentID);
                if (c.commentID > maxComment) maxComment = c.commentID;
                p.comments.push_back(c);
            }
            s.feed.allPosts.push_back(p);
        }
        require(s.feed.nextPostID > maxPost && s.feed.nextCommentID > maxComment, "Invalid next post/comment ID");
        std::string end; std::getline(in, end);
        require(end == "END" && in.peek() == std::char_traits<char>::eof(), "Truncated file or unexpected trailing data");
    }
    static void commit(SocialNetwork& target, SocialNetwork& source) noexcept {
        target.graph.users.swap(source.graph.users); target.graph.adj.swap(source.graph.adj);
        target.graph.nextID = source.graph.nextID;
        target.msgSystem.inboxes.swap(source.msgSystem.inboxes);
        target.msgSystem.allMessages.swap(source.msgSystem.allMessages);
        target.msgSystem.nextMessageID = source.msgSystem.nextMessageID;
        target.feed.allPosts.swap(source.feed.allPosts);
        target.feed.nextPostID = source.feed.nextPostID; target.feed.nextCommentID = source.feed.nextCommentID;
        target.undoStack.clear();
        ++target.revision;
    }
public:
    static bool load(SocialNetwork& target, const std::string& path, std::string& error) {
        try {
            require(std::filesystem::file_size(path) <= MAX_BYTES, "Save file exceeds 32 MiB limit");
            std::ifstream in(path, std::ios::binary);
            require(in.is_open(), "Cannot open save file");
            SocialNetwork candidate;
            read(in, candidate); // A failed load must leave the current network intact.
            commit(target, candidate); error.clear(); return true;
        } catch (const std::exception& e) { error = e.what(); return false; }
    }
    static bool save(const SocialNetwork& source, const std::string& path, std::string& error) {
        const std::string temporary = path + ".tmp", backup = path + ".bak";
        bool rotated = false;
        try {
            std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
            require(out.is_open(), "Cannot open temporary save file");
            write(out, source); out.flush();
            require(static_cast<bool>(out), "Failed to write complete save file");
            out.close(); require(!out.fail(), "Failed to close save file");
            SocialNetwork validation; std::string reason;
            require(load(validation, temporary, reason), "Written snapshot failed validation/size limits");
            if (std::filesystem::exists(path)) {
                // Keep corrupt saves and their backups available for recovery.
                require(load(validation, path, reason), "Existing save is corrupt; preserve it and choose a different save path");
                if (std::filesystem::exists(backup)) std::filesystem::remove(backup);
                std::filesystem::rename(path, backup); rotated = true;
            }
            std::filesystem::rename(temporary, path);
            error.clear(); return true;
        } catch (const std::exception& e) {
            error = e.what();
            std::error_code ec;
            if (rotated) {
                std::filesystem::rename(backup, path, ec);
                if (ec) error += "; previous snapshot remains at " + backup;
            }
            std::filesystem::remove(temporary, ec);
            return false;
        }
    }
};
