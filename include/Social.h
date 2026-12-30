#pragma once
#include <string>
#include <ctime>
#include <limits>
#include "Validation.h"
#include "MyVector.h"
#include "MyContainers.h"

struct Message {
    int messageID = -1;
    bool unread = true;
    int    fromID;
    int    toID;
    std::string content;
    time_t timestamp;

    Message() : fromID(-1), toID(-1), timestamp(0) {}
    Message(int f, int t, const std::string& c)
        : fromID(f), toID(t), content(c), timestamp(time(nullptr)) {}

    bool operator==(const Message& o) const {
        return messageID == o.messageID;
    }
};

class MessagingSystem {
    friend class Persistence;
private:
    struct InboxEntry {
        int userID;
        MyQueue<Message> inbox;

        InboxEntry() : userID(-1) {}
        InboxEntry(int id) : userID(id) {}

        bool operator==(const InboxEntry& o) const { return userID == o.userID; }
    };

    MyVector<InboxEntry> inboxes;
    MyVector<Message> allMessages; // Includes read messages; inbox queues contain only unread ones.
    int nextMessageID = 1;

    int findInboxIndex(int uid) const {
        for (int i = 0; i < inboxes.size(); i++)
            if (inboxes[i].userID == uid) return i;
        return -1;
    }

public:
    void registerUser(int uid) {
        if (findInboxIndex(uid) == -1)
            inboxes.push_back(InboxEntry(uid));
    }

    void unregisterUser(int uid) {
        int idx = findInboxIndex(uid);
        if (idx != -1) inboxes.removeAt(idx);

        for (int i = allMessages.size() - 1; i >= 0; i--) {
            if (allMessages[i].fromID == uid || allMessages[i].toID == uid)
                allMessages.removeAt(i);
        }

        for (int i = 0; i < inboxes.size(); i++) {
            MyVector<Message> kept;
            while (!inboxes[i].inbox.empty()) {
                Message m = inboxes[i].inbox.front();
                inboxes[i].inbox.dequeue();
                if (m.fromID != uid && m.toID != uid)
                    kept.push_back(m);
            }

            for (int j = 0; j < kept.size(); j++)
                inboxes[i].inbox.enqueue(kept[j]);
        }
    }

    bool sendMessage(int from, int to, const std::string& content) {
        int fromIdx = findInboxIndex(from);
        int toIdx = findInboxIndex(to);
        if (fromIdx == -1 || toIdx == -1) return false;

        if (!Validation::text(content) || nextMessageID == std::numeric_limits<int>::max()) return false;
        Message msg(from, to, content);
        msg.messageID = nextMessageID;
        allMessages.push_back(msg);
        try { inboxes[toIdx].inbox.enqueue(msg); }
        catch (...) { allMessages.pop_back(); throw; }
        ++nextMessageID;
        return true;
    }

    bool hasMessages(int uid) const {
        int idx = findInboxIndex(uid);
        if (idx == -1) return false;
        return !inboxes[idx].inbox.empty();
    }

    Message readNext(int uid) {
        int idx = findInboxIndex(uid);
        if (idx == -1 || inboxes[idx].inbox.empty())
            return Message();

        Message m = inboxes[idx].inbox.front();
        inboxes[idx].inbox.dequeue();
        for (int i = 0; i < allMessages.size(); ++i)
            if (allMessages[i].messageID == m.messageID) allMessages[i].unread = false;
        m.unread = false;
        return m;
    }

    int getMessageCount(int uid) const {
        int idx = findInboxIndex(uid);
        if (idx == -1) return 0;
        return inboxes[idx].inbox.size();
    }

    int lastMessageID() const { return nextMessageID - 1; }

    bool retractMessage(int messageID) {
        int index = -1;
        for (int i = 0; i < allMessages.size(); ++i)
            if (allMessages[i].messageID == messageID) { index = i; break; }
        if (index == -1) return false;
        int inboxIdx = findInboxIndex(allMessages[index].toID);
        allMessages.removeAt(index);
        if (inboxIdx != -1) {
            int count = inboxes[inboxIdx].inbox.size();
            for (int i = 0; i < count; ++i) {
                Message m = inboxes[inboxIdx].inbox.front();
                inboxes[inboxIdx].inbox.dequeue();
                if (m.messageID != messageID) inboxes[inboxIdx].inbox.enqueue(m);
            }
        }
        return true;
    }

    int messagesBetween(int a, int b) const {
        int count = 0;
        for (int i = 0; i < allMessages.size(); i++) {
            const Message& m = allMessages[i];
            if ((m.fromID == a && m.toID == b) ||
                (m.fromID == b && m.toID == a))
                count++;
        }
        return count;
    }
};

struct Post {
    struct Comment {
        int commentID;
        int userID;
        std::string content;
        time_t timestamp;

        Comment() : commentID(-1), userID(-1), timestamp(0) {}
        Comment(int cid, int uid, const std::string& c)
            : commentID(cid), userID(uid), content(c), timestamp(time(nullptr)) {}

        bool operator==(const Comment& o) const { return commentID == o.commentID; }
    };

    int    postID;
    int    authorID;
    std::string content;
    int    likes;
    time_t timestamp;
    MyVector<int> likedBy;
    MyVector<Comment> comments;

    Post() : postID(-1), authorID(-1), likes(0), timestamp(0) {}
    Post(int pid, int aid, const std::string& c)
        : postID(pid), authorID(aid), content(c), likes(0), timestamp(time(nullptr)) {}

    double feedScore() const {
        double age = difftime(time(nullptr), timestamp);
        double recency = 1.0 / (1.0 + age / 3600.0);   // Recency decays over hours.
        return recency * 0.6 + likes * 0.4;
    }

    bool operator==(const Post& o) const { return postID == o.postID; }
};

class NewsFeed {
    friend class Persistence;
private:
    MyVector<Post> allPosts;
    int nextPostID;
    int nextCommentID;

public:
    NewsFeed() : nextPostID(1), nextCommentID(1) {}

    int createPost(int authorID, const std::string& content) {
        if (!Validation::text(content) || nextPostID == std::numeric_limits<int>::max()) return -1;
        int pid = nextPostID++;
        allPosts.push_back(Post(pid, authorID, content));
        return pid;
    }

    bool likePost(int userID, int postID) {
        for (int i = 0; i < allPosts.size(); i++) {
            if (allPosts[i].postID == postID) {
                if (allPosts[i].likedBy.contains(userID)) return false;
                allPosts[i].likedBy.push_back(userID);
                allPosts[i].likes++;
                return true;
            }
        }
        return false;
    }

    bool unlikePost(int userID, int postID) {
        for (int i = 0; i < allPosts.size(); i++) {
            if (allPosts[i].postID == postID && allPosts[i].likedBy.contains(userID)) {
                allPosts[i].likedBy.remove(userID);
                allPosts[i].likes--;
                return true;
            }
        }
        return false;
    }

    bool deletePost(int postID) {
        for (int i = 0; i < allPosts.size(); i++) {
            if (allPosts[i].postID == postID) {
                allPosts.removeAt(i);
                return true;
            }
        }
        return false;
    }

    void deletePostsByAuthor(int authorID) {
        for (int i = allPosts.size() - 1; i >= 0; i--) {
            if (allPosts[i].authorID == authorID)
                allPosts.removeAt(i);
        }
    }

    void deleteUserActivity(int userID) {
        deletePostsByAuthor(userID);

        for (int i = 0; i < allPosts.size(); i++) {
            if (allPosts[i].likedBy.contains(userID)) {
                allPosts[i].likedBy.remove(userID);
                if (allPosts[i].likes > 0) allPosts[i].likes--;
            }

            for (int j = allPosts[i].comments.size() - 1; j >= 0; j--) {
                if (allPosts[i].comments[j].userID == userID)
                    allPosts[i].comments.removeAt(j);
            }
        }
    }

    int addComment(int postID, int userID, const std::string& content) {
        if (!Validation::text(content) || nextCommentID == std::numeric_limits<int>::max()) return -1;
        for (int i = 0; i < allPosts.size(); i++) {
            if (allPosts[i].postID == postID) {
                int cid = nextCommentID++;
                allPosts[i].comments.push_back(Post::Comment(cid, userID, content));
                return cid;
            }
        }
        return -1;
    }

    bool deleteComment(int commentID) {
        for (int i = 0; i < allPosts.size(); i++) {
            for (int j = 0; j < allPosts[i].comments.size(); j++) {
                if (allPosts[i].comments[j].commentID == commentID) {
                    allPosts[i].comments.removeAt(j);
                    return true;
                }
            }
        }
        return false;
    }

    Post* getPost(int postID) {
        for (int i = 0; i < allPosts.size(); i++)
            if (allPosts[i].postID == postID) return &allPosts[i];
        return nullptr;
    }

    MyVector<Post> getFeed(int uid, const MyVector<int>& followedIDs, int topN = 10) {
        (void)uid;

        MyVector<Post> candidates;
        for (int i = 0; i < allPosts.size(); i++) {
            if (followedIDs.contains(allPosts[i].authorID))
                candidates.push_back(allPosts[i]);
        }

        MyMinHeap<int> heap; // Negative scores give max-heap ordering.
        for (int i = 0; i < candidates.size(); i++)
            heap.push(-candidates[i].feedScore(), i);

        MyVector<Post> result;
        int count = 0;
        while (!heap.empty() && count < topN) {
            auto top = heap.top(); heap.pop();
            result.push_back(candidates[top.value]);
            count++;
        }
        return result;
    }

    const MyVector<Post>& getAllPosts() const { return allPosts; }
};
