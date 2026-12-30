#pragma once
#include <string>
#include <iostream>
#include "Graph.h"
#include "Social.h"
#include "MyContainers.h"
#include "Ranking.h"

enum class ActionType {
    ADD_FRIENDSHIP, REMOVE_FRIENDSHIP,
    LIKE_POST, CREATE_POST, SEND_MESSAGE, ADD_USER, ADD_COMMENT
};

struct Action {
    ActionType type;
    int param1, param2, param3;
    std::string strParam;
    Edge edgeSnapshot;
    bool hasEdgeSnapshot;

    Action() : type(ActionType::ADD_USER), param1(-1), param2(-1), param3(-1),
               hasEdgeSnapshot(false) {}
    Action(ActionType t, int p1, int p2 = -1, const std::string& s = "", int p3 = -1)
        : type(t), param1(p1), param2(p2), param3(p3), strParam(s),
          hasEdgeSnapshot(false) {}
    bool operator==(const Action& o) const {
        return type == o.type && param1 == o.param1 && param2 == o.param2;
    }
};

struct Recommendation {
    int userID;
    std::string name;
    double score;
    bool operator>(const Recommendation& o) const { return score > o.score; }
    bool operator==(const Recommendation& o) const { return userID == o.userID; }
};

class SocialNetwork {
    friend class Persistence;
private:
    Graph          graph;
    MessagingSystem msgSystem;
    NewsFeed       feed;
    MyStack<Action> undoStack;

    static const int UNDO_LIMIT = 5;
    unsigned long long revision = 0;

    void pushAction(const Action& a) {
        undoStack.push(a);
        ++revision;
    }

public:
    SocialNetwork() : undoStack(UNDO_LIMIT) {}
    unsigned long long version() const { return revision; }

    // Users
    int addUser(const std::string& name, int age) {
        int id = graph.addUser(name, age);
        if (id == -1) return -1;
        msgSystem.registerUser(id);
        pushAction(Action(ActionType::ADD_USER, id, -1, name));
        return id;
    }

    bool removeUser(int uid) {
        if (!graph.removeUser(uid)) return false;

        msgSystem.unregisterUser(uid);
        feed.deleteUserActivity(uid);
        undoStack.clear();
        ++revision;
        return true;
    }

    bool userExists(int uid) const { return graph.userExists(uid); }

    User& getUser(int uid) { return graph.getUser(uid); }

    bool addInterest(int uid, const std::string& interest) {
        std::string value = Validation::trim(interest);
        if (!graph.userExists(uid) || !Validation::text(value, 100) ||
            graph.getUser(uid).interests.contains(value)) return false;
        graph.addInterest(uid, value);
        graph.refreshSharedInterestWeights(uid);
        ++revision;
        return true;
    }

    bool updateUser(int uid, const std::string& name, int age) {
        if (!graph.userExists(uid) || !Validation::profile(name, age)) return false;
        User& user = graph.getUser(uid);
        user.name = Validation::trim(name); user.age = age;
        ++revision;
        return true;
    }
    bool setOnline(int uid) {
        if (!graph.userExists(uid)) return false;
        graph.setStatus(uid, UserStatus::ONLINE); ++revision; return true;
    }
    bool setOffline(int uid) {
        if (!graph.userExists(uid)) return false;
        graph.setStatus(uid, UserStatus::OFFLINE); ++revision; return true;
    }

    MyVector<int> getAllUserIDs() const { return graph.getAllUserIDs(); }
    int userCount() const { return graph.userCount(); }

    // Relationships
    bool addFriendship(int from, int to) {
        bool ok = graph.addFriendship(from, to, 1, 0);
        if (ok) pushAction(Action(ActionType::ADD_FRIENDSHIP, from, to));
        return ok;
    }

    bool removeFriendship(int from, int to) {
        // Undo needs the old counters; shared interests are recalculated.
        Edge* oldEdge = graph.getEdge(from, to);
        Action undoAction(ActionType::REMOVE_FRIENDSHIP, from, to);
        if (oldEdge) {
            undoAction.edgeSnapshot = *oldEdge;
            undoAction.hasEdgeSnapshot = true;
        }

        bool ok = graph.removeFriendship(from, to);
        if (ok) pushAction(undoAction);
        return ok;
    }

    bool areFriends(int from, int to) const { return graph.edgeExists(from, to); }

    bool recordInteraction(int from, int to) {
        if (!graph.updateEdgeWeight(from, to, 1, 0)) return false;
        graph.addActivityScore(from, 0.5);
        ++revision;
        return true;
    }

    // Messages
    bool sendMessage(int from, int to, const std::string& content) {
        Edge* forward = graph.getEdge(from, to);
        Edge* reverse = graph.getEdge(to, from);
        if ((forward && forward->messages == std::numeric_limits<int>::max()) ||
            (reverse && reverse->messages == std::numeric_limits<int>::max())) return false;
        bool ok = msgSystem.sendMessage(from, to, content);
        if (ok) {
            // Update either direction only if its edge exists.
            graph.updateEdgeWeight(from, to, 0, 1);
            graph.updateEdgeWeight(to, from, 0, 1);
            graph.addActivityScore(from, 1.0);
            pushAction(Action(ActionType::SEND_MESSAGE, from, to, content, msgSystem.lastMessageID()));
        }
        return ok;
    }

    Message readMessage(int uid) {
        Message m = msgSystem.readNext(uid);
        if (m.messageID != -1) ++revision;
        return m;
    }
    bool hasMessages(int uid) const { return msgSystem.hasMessages(uid); }
    int messageCount(int uid) const { return msgSystem.getMessageCount(uid); }

    // Posts and feed
    int createPost(int uid, const std::string& content) {
        if (!graph.userExists(uid)) return -1;

        int pid = feed.createPost(uid, content);
        if (pid == -1) return -1;
        graph.addActivityScore(uid, 2.0);
        pushAction(Action(ActionType::CREATE_POST, uid, pid, content));
        return pid;
    }

    bool likePost(int userID, int postID) {
        if (!graph.userExists(userID)) return false;

        bool ok = feed.likePost(userID, postID);
        if (ok) {
            graph.addActivityScore(userID, 0.5);
            pushAction(Action(ActionType::LIKE_POST, userID, postID));
        }
        return ok;
    }

    bool likePost(int postID) {
        MyVector<int> ids = graph.getAllUserIDs();
        if (ids.empty()) return false;
        return likePost(ids[0], postID);
    }

    bool unlikePost(int userID, int postID) {
        bool ok = feed.unlikePost(userID, postID);
        if (ok) { graph.addActivityScore(userID, -0.5); ++revision; }
        return ok;
    }

    int commentPost(int userID, int postID, const std::string& content) {
        if (!graph.userExists(userID)) return -1;

        int cid = feed.addComment(postID, userID, content);
        if (cid != -1) {
            graph.addActivityScore(userID, 1.0);
            pushAction(Action(ActionType::ADD_COMMENT, userID, postID, content, cid));
        }
        return cid;
    }

    MyVector<Post> getNewsFeed(int uid) {
        MyVector<int> followed = graph.neighbours(uid);
        return feed.getFeed(uid, followed);
    }

    const MyVector<Post>& getAllPosts() const { return feed.getAllPosts(); }

    // Undo
    bool undo() {
        if (undoStack.empty()) return false;
        Action a = undoStack.top();
        undoStack.pop();
        ++revision;

        switch (a.type) {
            case ActionType::ADD_FRIENDSHIP:
                graph.removeFriendship(a.param1, a.param2);
                std::cout << "  [Undo] Removed friendship " << a.param1 << " -> " << a.param2 << "\n";
                break;
            case ActionType::REMOVE_FRIENDSHIP:
                if (a.hasEdgeSnapshot) {
                    graph.addFriendshipWithStats(
                        a.param1, a.param2,
                        a.edgeSnapshot.interactions,
                        a.edgeSnapshot.messages,
                        a.edgeSnapshot.sharedInterests
                    );
                } else {
                    graph.addFriendship(a.param1, a.param2);
                }
                std::cout << "  [Undo] Restored friendship " << a.param1 << " -> " << a.param2 << "\n";
                break;
            case ActionType::LIKE_POST:
                if (unlikePost(a.param1, a.param2))
                    std::cout << "  [Undo] Unliked post " << a.param2 << "\n";
                else
                    std::cout << "  [Undo] Post like was already gone\n";
                break;
            case ActionType::CREATE_POST:
                if (feed.deletePost(a.param2)) {
                    graph.addActivityScore(a.param1, -2.0);
                    std::cout << "  [Undo] Deleted post " << a.param2 << "\n";
                } else {
                    std::cout << "  [Undo] Post was already deleted\n";
                }
                break;
            case ActionType::SEND_MESSAGE:
                if (msgSystem.retractMessage(a.param3)) {
                    graph.updateEdgeWeight(a.param1, a.param2, 0, -1);
                    graph.updateEdgeWeight(a.param2, a.param1, 0, -1);
                    graph.addActivityScore(a.param1, -1.0);
                    std::cout << "  [Undo] Retracted message\n";
                } else {
                    std::cout << "  [Undo] Message was already removed\n";
                }
                break;
            case ActionType::ADD_USER: {
                MyStack<Action> remaining(undoStack);
                if (removeUser(a.param1))
                    std::cout << "  [Undo] Removed user " << a.param1 << "\n";
                else
                    std::cout << "  [Undo] User was already removed\n";
                undoStack = remaining;
                break;
            }
            case ActionType::ADD_COMMENT:
                if (feed.deleteComment(a.param3)) {
                    graph.addActivityScore(a.param1, -1.0);
                    std::cout << "  [Undo] Deleted comment " << a.param3 << "\n";
                } else {
                    std::cout << "  [Undo] Comment was already deleted\n";
                }
                break;
        }
        return true;
    }

    int undoCount() const { return undoStack.size(); }

    // Recommendations
    MyVector<Recommendation> recommendFriends(int uid, int topN = 5) {
        if (!graph.userExists(uid)) return MyVector<Recommendation>();

        MyVector<int> allIDs = graph.getAllUserIDs();
        const User& me = graph.getUser(uid);
        MyVector<int> myFriends = graph.neighbours(uid);

        MyMinHeap<int> heap; // Negative scores put the best candidate at the top.

        for (int i = 0; i < allIDs.size(); i++) {
            int cand = allIDs[i];
            if (cand == uid || myFriends.contains(cand)) continue;

            double score = 0.0;

            MyVector<int> theirFriends = graph.neighbours(cand);
            for (int j = 0; j < myFriends.size(); j++)
                if (theirFriends.contains(myFriends[j])) score += 3.0;

            score += me.sharedInterestsWith(graph.getUser(cand)) * 2.0;

            score += graph.getUser(cand).activityScore * 0.1;

            heap.push(-score, cand);
        }

        MyVector<Recommendation> result;
        int count = 0;
        while (!heap.empty() && count < topN) {
            auto top = heap.top(); heap.pop();
            Recommendation r;
            r.userID = top.value;
            r.name   = graph.getUser(top.value).name;
            r.score  = -top.priority;
            result.push_back(r);
            count++;
        }
        return result;
    }

    MyVector<int> strongestPath(int src, int dst) {
        return graph.getPath(src, dst);
    }

    MyVector<MyVector<int>> detectCommunities() {
        return graph.findSCC();
    }

    MyVector<int> matchByInterest(const std::string& interest) {
        MyVector<int> result;
        std::string query = Validation::trim(interest);
        for (const User& u : graph.getUsers())
            if (u.interests.contains(query)) result.push_back(u.userID);
        return result;
    }

    MyVector<RankEntry> rankingInput() const {
        MyVector<RankEntry> input;
        // Avoid a separate linear ID lookup for every user.
        for (const User& u : graph.getUsers()) input.push_back(RankEntry(u.userID,u.activityScore));
        return input;
    }
    MyVector<int> rankUsersByActivity(bool useInsertion = false) const {
        auto input = rankingInput();
        auto rows = useInsertion ? Ranking::insertion(input) : Ranking::heap(input);
        MyVector<int> ranked;
        for (const auto& row : rows) ranked.push_back(row.userID);
        return ranked;
    }

    void printUser(int uid) const {
        if (!graph.userExists(uid)) {
            std::cout << "  User not found.\n";
            return;
        }
        const User& u = graph.getUser(uid);
        std::cout << "  +- User #" << u.userID << " ----------------------\n";
        std::cout << "  |  Name   : " << u.name << "\n";
        std::cout << "  |  Age    : " << u.age << "\n";
        std::cout << "  |  Status : " << (u.status == UserStatus::ONLINE ? "Online" : "Offline") << "\n";
        std::cout << "  |  Score  : " << u.activityScore << "\n";
        std::cout << "  |  Interests: ";
        for (int i = 0; i < u.interests.size(); i++) {
            std::cout << u.interests[i];
            if (i < u.interests.size() - 1) std::cout << ", ";
        }
        std::cout << "\n  +------------------------------------\n";
    }

    void printFriends(int uid) const {
        if (!graph.userExists(uid)) { std::cout << "  User not found.\n"; return; }
        MyVector<int> nbrs = graph.neighbours(uid);
        std::cout << "  Friends of " << graph.getUser(uid).name << " (" << nbrs.size() << "):\n";
        for (int i = 0; i < nbrs.size(); i++) {
            const User& f = graph.getUser(nbrs[i]);
            Edge* e = const_cast<Graph&>(graph).getEdge(uid, nbrs[i]);
            std::cout << "    -> #" << f.userID << " " << f.name
                      << "  [weight=" << (e ? e->weight : 0) << "]\n";
        }
    }

    const Graph& getGraph() const { return graph; }
    Graph& getGraph() { return graph; }
};
