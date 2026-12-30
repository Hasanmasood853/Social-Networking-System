#include <iostream>
#include <string>
#include <limits>
#include "SocialNetwork.h"
#include "Persistence.h"
#include <cstdlib>
#include <cerrno>

struct InputClosed {};
std::string readLine(const std::string& prompt) {
    std::string s;
    std::cout << prompt;
    if (!std::getline(std::cin, s)) throw InputClosed{};
    return s;
}
int readInt(const std::string& prompt) {
    while (true) {
        std::string input = Validation::trim(readLine(prompt));
        char* end = nullptr; errno = 0;
        long value = std::strtol(input.c_str(), &end, 10);
        if (!input.empty() && end == input.c_str() + input.size() && errno != ERANGE &&
            value >= std::numeric_limits<int>::min() && value <= std::numeric_limits<int>::max())
            return static_cast<int>(value);
        std::cout << "  Invalid integer. Please enter a whole number.\n";
    }
}

std::string dataPath = "sociallink.data";
unsigned long long savedVersion = 0;
bool haveSnapshot = false;
bool checkpoint(SocialNetwork& sn, bool force = false) {
    if (!force && haveSnapshot && savedVersion == sn.version()) return true;
    std::string error;
    if (!Persistence::save(sn, dataPath, error)) {
        std::cout << "  Save failed: " << error << "\n  Changes remain in memory; retry Save Now.\n";
        return false;
    }
    savedVersion = sn.version(); haveSnapshot = true;
    if (force) std::cout << "  Saved to " << dataPath << "\n";
    return true;
}

void printBanner() {
    std::cout << "\n";
    std::cout << "  +==================================================+\n";
    std::cout << "  |          S O C I A L L I N K  v1.0              |\n";
    std::cout << "  |     Advanced Social Network Backend System       |\n";
    std::cout << "  +==================================================+\n\n";
}

void showMainMenu() {
    std::cout << "\n  ============ MAIN MENU ============\n";
    std::cout << "  [1] User & Network Management\n";
    std::cout << "  [2] Friendship Management\n";
    std::cout << "  [3] Messaging System\n";
    std::cout << "  [4] Posts & News Feed\n";
    std::cout << "  [5] Algorithms & Analytics\n";
    std::cout << "  [6] Undo Last Action\n";
    std::cout << "  [7] Save Now\n";
    std::cout << "  [8] Reload Saved Data (resets undo history)\n";
    std::cout << "  [0] Save & Exit\n";
    std::cout << "  -----------------------------------\n";
}

void showUserMenu() {
    std::cout << "\n  ---- User & Network ----\n";
    std::cout << "  [1] Add User\n";
    std::cout << "  [2] Remove User\n";
    std::cout << "  [3] View User Profile\n";
    std::cout << "  [4] List All Users\n";
    std::cout << "  [5] Add Interest to User\n";
    std::cout << "  [6] Set User Online/Offline\n";
    std::cout << "  [7] Edit User Name/Age\n";
    std::cout << "  [0] Back\n";
}

void showFriendMenu() {
    std::cout << "\n  ---- Friendship ----\n";
    std::cout << "  [1] Follow (Add Friendship A -> B)\n";
    std::cout << "  [2] Unfollow (Remove Friendship)\n";
    std::cout << "  [3] View Friends of User\n";
    std::cout << "  [4] Record Interaction\n";
    std::cout << "  [0] Back\n";
}

void showMsgMenu() {
    std::cout << "\n  ---- Messaging ----\n";
    std::cout << "  [1] Send Message\n";
    std::cout << "  [2] Read Next Message (Inbox)\n";
    std::cout << "  [3] Check Inbox Count\n";
    std::cout << "  [0] Back\n";
}

void showPostMenu() {
    std::cout << "\n  ---- Posts & News Feed ----\n";
    std::cout << "  [1] Create Post\n";
    std::cout << "  [2] Like a Post\n";
    std::cout << "  [3] Comment on a Post\n";
    std::cout << "  [4] View News Feed\n";
    std::cout << "  [5] View All Posts\n";
    std::cout << "  [0] Back\n";
}

void showAnalyticsMenu() {
    std::cout << "\n  ---- Algorithms & Analytics ----\n";
    std::cout << "  [1] Friend Recommendations\n";
    std::cout << "  [2] Connection Path (Dijkstra: minimum inverse-strength cost)\n";
    std::cout << "  [3] Detect Communities (SCC)\n";
    std::cout << "  [4] Match Users by Interest\n";
    std::cout << "  [5] User Ranking by Activity\n";
    std::cout << "  [6] Compare Ranking Algorithms (Heap / Insertion Sort)\n";
    std::cout << "  [0] Back\n";
}

void handleUsers(SocialNetwork& sn) {
    while (true) {
        checkpoint(sn);
        showUserMenu();
        int choice = readInt("  Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            std::string name = readLine("  Name: ");
            int age = readInt("  Age: ");
            int id = sn.addUser(name, age);
            if (id < 0) std::cout << "  Invalid profile: name required (max 100 characters), age 1-120.\n";
            else std::cout << "  OK User created. ID = " << id << "\n";
        }
        else if (choice == 2) {
            int uid = readInt("  User ID to remove: ");
            std::cout << (sn.removeUser(uid) ? "  OK Removed. Undo history cleared after user deletion.\n" : "  X Not found.\n");
        }
        else if (choice == 3) {
            int uid = readInt("  User ID: ");
            sn.printUser(uid);
        }
        else if (choice == 4) {
            MyVector<int> ids = sn.getAllUserIDs();
            std::cout << "\n  All Users (" << ids.size() << "):\n";
            for (int i = 0; i < ids.size(); i++) {
                const User& u = sn.getUser(ids[i]);
                std::cout << "    #" << u.userID << "  " << u.name
                          << "  (age=" << u.age << ")"
                          << "  score=" << u.activityScore
                          << "  " << (u.status == UserStatus::ONLINE ? "[ONLINE]" : "[OFFLINE]") << "\n";
            }
        }
        else if (choice == 5) {
            int uid = readInt("  User ID: ");
            std::string interest = readLine("  Interest: ");
            std::cout << (sn.addInterest(uid, interest) ? "  OK Interest added.\n" :
                "  Failed: invalid user, blank/long interest or duplicate interest.\n");
        }
        else if (choice == 6) {
            int uid = readInt("  User ID: ");
            int s = readInt("  [1] Online  [2] Offline: ");
            bool ok = s == 1 ? sn.setOnline(uid) : (s == 2 ? sn.setOffline(uid) : false);
            std::cout << (ok ? "  OK Status updated.\n" : "  Invalid user or status option.\n");
        }
        else if (choice == 7) {
            int uid = readInt("  User ID: ");
            std::string name = readLine("  New name: ");
            int age = readInt("  New age (1-120): ");
            std::cout << (sn.updateUser(uid, name, age) ? "  Profile updated.\n" : "  Invalid user/profile.\n");
        }
        else std::cout << "  Invalid option.\n";
    }
}

void handleFriendships(SocialNetwork& sn) {
    while (true) {
        checkpoint(sn);
        showFriendMenu();
        int choice = readInt("  Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            int from = readInt("  From (User ID): ");
            int to   = readInt("  To   (User ID): ");
            std::cout << (sn.addFriendship(from, to) ? "  OK Friendship added.\n" : "  X Could not add.\n");
        }
        else if (choice == 2) {
            int from = readInt("  From (User ID): ");
            int to   = readInt("  To   (User ID): ");
            std::cout << (sn.removeFriendship(from, to) ? "  OK Removed.\n" : "  X Not found.\n");
        }
        else if (choice == 3) {
            int uid = readInt("  User ID: ");
            sn.printFriends(uid);
        }
        else if (choice == 4) {
            int from = readInt("  From (User ID): ");
            int to   = readInt("  To   (User ID): ");
            std::cout << (sn.recordInteraction(from, to) ? "  OK Interaction recorded & edge weight updated.\n" :
                "  Failed: an existing directed follow relationship is required.\n");
        }
        else std::cout << "  Invalid option.\n";
    }
}

void handleMessaging(SocialNetwork& sn) {
    while (true) {
        checkpoint(sn);
        showMsgMenu();
        int choice = readInt("  Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            int from = readInt("  Your User ID: ");
            int to   = readInt("  Recipient ID: ");
            std::string msg = readLine("  Message: ");
            std::cout << (sn.sendMessage(from, to, msg) ? "  OK Sent.\n" : "  X Failed (invalid sender/recipient or blank/long message).\n");
        }
        else if (choice == 2) {
            int uid = readInt("  Your User ID: ");
            if (!sn.userExists(uid)) {
                std::cout << "  User not found.\n";
            } else if (!sn.hasMessages(uid)) {
                std::cout << "  Inbox is empty.\n";
            } else {
                Message m = sn.readMessage(uid);
                std::cout << "  +- Message from #" << m.fromID << " ---------\n";
                std::cout << "  |  " << m.content << "\n";
                std::cout << "  +--------------------------------\n";
            }
        }
        else if (choice == 3) {
            int uid = readInt("  User ID: ");
            if (!sn.userExists(uid)) { std::cout << "  User not found.\n"; continue; }
            std::cout << "  Messages in inbox: " << sn.messageCount(uid) << "\n";
        }
        else std::cout << "  Invalid option.\n";
    }
}

void printPostWithComments(const Post& p) {
    std::cout << "  [Post #" << p.postID << "] by User #" << p.authorID
              << "  likes=" << p.likes << "\n";
    std::cout << "    " << p.content << "\n";
    for (int j = 0; j < p.comments.size(); j++) {
        std::cout << "      [Comment #" << p.comments[j].commentID
                  << " by User #" << p.comments[j].userID << "] "
                  << p.comments[j].content << "\n";
    }
}

void handlePostsFinal(SocialNetwork& sn) {
    while (true) {
        checkpoint(sn);
        showPostMenu();
        int choice = readInt("  Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            int uid = readInt("  Author User ID: ");
            std::string content = readLine("  Post content: ");
            int pid = sn.createPost(uid, content);
            if (pid == -1) std::cout << "  Could not create post (invalid user or blank/long content).\n";
            else std::cout << "  Post created. Post ID = " << pid << "\n";
        }
        else if (choice == 2) {
            int uid = readInt("  Your User ID: ");
            int pid = readInt("  Post ID to like: ");
            std::cout << (sn.likePost(uid, pid)
                ? "  Liked.\n"
                : "  Could not like (invalid user/post or already liked).\n");
        }
        else if (choice == 3) {
            int uid = readInt("  Your User ID: ");
            int pid = readInt("  Post ID to comment on: ");
            std::string text = readLine("  Comment: ");
            int cid = sn.commentPost(uid, pid, text);
            if (cid == -1) std::cout << "  Could not comment (invalid user/post or blank/long content).\n";
            else std::cout << "  Comment added. Comment ID = " << cid << "\n";
        }
        else if (choice == 4) {
            int uid = readInt("  User ID (view their feed): ");
            if (!sn.userExists(uid)) { std::cout << "  User not found.\n"; continue; }
            MyVector<Post> feedPosts = sn.getNewsFeed(uid);
            if (feedPosts.empty()) {
                std::cout << "  Feed is empty (follow users or they haven't posted).\n";
            } else {
                std::cout << "\n  News Feed\n";
                for (int i = 0; i < feedPosts.size(); i++) {
                    printPostWithComments(feedPosts[i]);
                    std::cout << "\n";
                }
            }
        }
        else if (choice == 5) {
            const MyVector<Post>& posts = sn.getAllPosts();
            std::cout << "\n  All Posts (" << posts.size() << "):\n";
            for (int i = 0; i < posts.size(); i++) {
                printPostWithComments(posts[i]);
            }
        }
        else std::cout << "  Invalid option.\n";
    }
}

void handleAnalytics(SocialNetwork& sn) {
    while (true) {
        checkpoint(sn);
        showAnalyticsMenu();
        int choice = readInt("  Choice: ");
        if (choice == 0) return;

        if (choice == 1) {
            int uid = readInt("  User ID: ");
            if (!sn.userExists(uid)) { std::cout << "  User not found.\n"; continue; }
            MyVector<Recommendation> recs = sn.recommendFriends(uid, 5);
            if (recs.empty()) {
                std::cout << "  No recommendations available.\n";
            } else {
                std::cout << "\n  -- Friend Recommendations -------------\n";
                for (int i = 0; i < recs.size(); i++) {
                    std::cout << "  " << (i+1) << ". #" << recs[i].userID
                              << " " << recs[i].name
                              << "  [score=" << recs[i].score << "]\n";
                }
            }
        }
        else if (choice == 2) {
            int src = readInt("  Source User ID: ");
            int dst = readInt("  Destination User ID: ");
            if (!sn.userExists(src) || !sn.userExists(dst)) { std::cout << "  User not found.\n"; continue; }
            MyVector<int> path = sn.strongestPath(src, dst);
            if (path.empty()) {
                std::cout << "  No path found.\n";
            } else {
                std::cout << "  Minimum inverse-strength cost path: ";
                for (int i = 0; i < path.size(); i++) {
                    if (i > 0) std::cout << " -> ";
                    std::cout << "#" << path[i];
                    if (sn.userExists(path[i]))
                        std::cout << "(" << sn.getUser(path[i]).name << ")";
                }
                std::cout << "\n";
            }
        }
        else if (choice == 3) {
            MyVector<MyVector<int>> sccs = sn.detectCommunities();
            std::cout << "\n  -- Communities (SCCs) -----------------\n";
            std::cout << "  Found " << sccs.size() << " communities:\n";
            for (int i = 0; i < sccs.size(); i++) {
                std::cout << "  Community " << (i+1) << ": ";
                for (int j = 0; j < sccs[i].size(); j++) {
                    int uid = sccs[i][j];
                    std::cout << "#" << uid;
                    if (sn.userExists(uid)) std::cout << "(" << sn.getUser(uid).name << ")";
                    if (j < sccs[i].size()-1) std::cout << ", ";
                }
                std::cout << "\n";
            }
        }
        else if (choice == 4) {
            std::string interest = readLine("  Interest to search: ");
            MyVector<int> matches = sn.matchByInterest(interest);
            std::cout << "  Users with interest '" << interest << "': ";
            if (matches.empty()) { std::cout << "None\n"; continue; }
            for (int i = 0; i < matches.size(); i++) {
                std::cout << "#" << matches[i];
                if (sn.userExists(matches[i])) std::cout << "(" << sn.getUser(matches[i]).name << ")";
                if (i < matches.size()-1) std::cout << ", ";
            }
            std::cout << "\n";
        }
        else if (choice == 5) {
            MyVector<int> ranked = sn.rankUsersByActivity();
            std::cout << "\n  -- User Rankings (by Activity) --------\n";
            for (int i = 0; i < ranked.size(); i++) {
                int uid = ranked[i];
                const User& u = sn.getUser(uid);
                std::cout << "  " << (i+1) << ". #" << uid << " " << u.name
                          << "  [score=" << u.activityScore << "]\n";
            }
        }
        else if (choice == 6) Ranking::printComparison(sn.rankingInput());
        else std::cout << "  Invalid option.\n";
    }
}

void loadDemoData(SocialNetwork& sn) {
    std::cout << "\n  Loading demo data...\n";

    int ali   = sn.addUser("Ali",    22);
    int sara  = sn.addUser("Sara",   25);
    int usman = sn.addUser("Usman",  30);
    int hina  = sn.addUser("Hina",   28);
    int omar  = sn.addUser("Omar",   21);
    int zara  = sn.addUser("Zara",   24);

    sn.addInterest(ali,   "AI");      sn.addInterest(ali,   "Gaming");
    sn.addInterest(sara,  "AI");      sn.addInterest(sara,  "Music");
    sn.addInterest(usman, "Sports");  sn.addInterest(usman, "Gaming");
    sn.addInterest(hina,  "Music");   sn.addInterest(hina,  "Travel");
    sn.addInterest(omar,  "AI");      sn.addInterest(omar,  "Travel");
    sn.addInterest(zara,  "Gaming");  sn.addInterest(zara,  "Music");

    sn.addFriendship(ali,   sara);
    sn.addFriendship(sara,  ali);
    sn.addFriendship(ali,   usman);
    sn.addFriendship(usman, ali);
    sn.addFriendship(sara,  hina);
    sn.addFriendship(hina,  sara);
    sn.addFriendship(usman, omar);
    sn.addFriendship(omar,  zara);
    sn.addFriendship(zara,  hina);

    sn.recordInteraction(ali, sara);
    sn.recordInteraction(ali, sara);
    sn.recordInteraction(ali, usman);
    sn.sendMessage(ali, sara, "Hey Sara! How are you?");
    sn.sendMessage(sara, ali, "Doing great! You?");
    sn.sendMessage(usman, omar, "Game tonight?");

    sn.createPost(ali,   "Just finished reading a paper on AI transformers!");
    sn.createPost(sara,  "Loving the new playlist I made. Music heals the soul.");
    sn.createPost(usman, "Great match today. Sports builds character!");
    sn.createPost(hina,  "Travel tip: Always carry a power bank.");
    sn.likePost(sara, 1);
    sn.likePost(usman, 1);
    sn.likePost(ali, 2);
    sn.likePost(hina, 3);
    sn.commentPost(sara, 1, "This is a great read.");
    sn.commentPost(ali, 2, "Share the playlist!");

    sn.setOnline(ali);
    sn.setOnline(sara);
    sn.setOnline(omar);

    std::cout << "  OK Demo data loaded (6 users, 9 friendships, 4 posts).\n";
    std::cout << "  User IDs: Ali=" << ali << " Sara=" << sara
              << " Usman=" << usman << " Hina=" << hina
              << " Omar=" << omar << " Zara=" << zara << "\n";
}

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--data") dataPath = argv[2];
    else if (argc != 1) { std::cerr << "Usage: sociallink [--data path]\n"; return 1; }
    SocialNetwork sn;
    printBanner();
    try {
        std::string error;
        bool exists = std::filesystem::exists(dataPath);
        bool backup = !exists && std::filesystem::exists(dataPath + ".bak");
        if (exists || backup) {
            std::string source = backup ? dataPath + ".bak" : dataPath;
            if (!Persistence::load(sn, source, error)) {
                std::cerr << "Load failed: " << error << "\nExisting files preserved. Use --data with a valid backup or a new path.\n";
                return 1;
            }
            savedVersion = sn.version(); haveSnapshot = true;
            std::cout << "  Loaded " << sn.userCount() << " users from " << source << "\n";
            if (backup && !checkpoint(sn, true)) return 1;
        } else {
            int demo;
            do { demo = readInt("  No saved data. Load demo? [1=Yes / 0=No]: "); } while (demo != 0 && demo != 1);
            if (demo == 1) loadDemoData(sn);
            if (!checkpoint(sn, true)) std::cout << "  Choose a writable --data path if saving keeps failing.\n";
        }
        while (true) {
            checkpoint(sn);
            showMainMenu();
            int choice = readInt("  Choice: ");
            switch (choice) {
                case 0:
                    if (!checkpoint(sn)) return 1;
                    std::cout << "  Goodbye! Data saved.\n"; return 0;
                case 1: handleUsers(sn); break;
                case 2: handleFriendships(sn); break;
                case 3: handleMessaging(sn); break;
                case 4: handlePostsFinal(sn); break;
                case 5: handleAnalytics(sn); break;
                case 6: if (!sn.undo()) std::cout << "  Nothing to undo.\n"; break;
                case 7: checkpoint(sn, true); break;
                case 8:
                    if (readInt("  Reload saved state and clear undo history? [1=Yes]: ") != 1) break;
                    if (Persistence::load(sn, dataPath, error)) {
                        savedVersion = sn.version(); haveSnapshot = true; std::cout << "  Saved data loaded.\n";
                    } else std::cout << "  Load failed; current session unchanged: " << error << "\n";
                    break;
                default: std::cout << "  Invalid option.\n";
            }
        }
    } catch (const InputClosed&) {
        std::cout << "\n  Input closed. Saving completed operations...\n";
        return checkpoint(sn) ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "  Operation failed: " << error.what() << "\nLast successful save is preserved.\n";
        return 1;
    }
}
