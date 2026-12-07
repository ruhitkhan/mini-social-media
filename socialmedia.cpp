#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <limits>

using namespace std;

// 1. CUSTOM EXCEPTION (Inherits from std::exception)
class AppException : public exception {
private:
    string message;
public:
    AppException(const string& msg) : message(msg) {}
    const char* what() const noexcept override {
        return message.c_str();
    }
};

// 2. C++ INTERFACE (Pure abstract class with no data members)
class IEngageable {
public:
    virtual void addLike() = 0;
    virtual void addShare() = 0;
    virtual ~IEngageable() = default;
};

// 3. USER CLASS (Encapsulation, Static Member, Constructor Overloading, Operator Overloading)
class User {
private:
    int id;
    string username;
    string bio;
    static int nextId; // Shared counter across all users

public:
    // Constructor overloading: with or without a bio
    User(const string& uname) : User(uname, "No bio yet.") {}

    User(const string& uname, const string& userBio)
        : id(0), username(uname), bio(userBio) {
        if (uname.length() < 3) {
            throw invalid_argument("Username must be at least 3 characters.");
        }
        id = nextId++;
    }

    string getUsername() const { return username; }
    string getBio() const { return bio; }

    void showProfile() const {
        cout << "ID: " << id << " | @" << username << " - " << bio << "\n";
    }

    // Operator Overloading: compare two User objects
    bool operator==(const User& other) const {
        return username == other.username;
    }
};
int User::nextId = 101;

// 4. ABSTRACT BASE CLASS: Post (Implements IEngageable)
class Post : public IEngageable {
private:
    int postId;
    string author;
    static int nextPostId; // Shared counter across all posts

protected:
    string text;
    int likes;
    int shares;

    void printStats() const {
        cout << "Likes: " << likes << " | Shares: " << shares
             << " | Score: " << getEngagement() << "\n";
    }

public:
    // Parameterized Constructor
    Post(const string& auth, const string& content)
        : postId(0), author(auth), text(content), likes(0), shares(0) {
        if (content.empty()) {
            throw AppException("Post text cannot be empty!");
        }
        postId = nextPostId++;
    }

    // Copy Constructor (copies another Post's data but gets a fresh Post ID)
    Post(const Post& other)
        : postId(nextPostId++), author(other.author), text(other.text),
          likes(other.likes), shares(other.shares) {}

    virtual ~Post() {} // Virtual destructor for safe deletion via base pointer

    int getPostId() const { return postId; }
    string getAuthor() const { return author; }

    // Interface methods
    void addLike() override { likes++; }
    void addShare() override { shares++; }

    // Pure Virtual Functions -> Makes Post an Abstract Class
    virtual void display() const = 0;
    virtual double getEngagement() const = 0;
};
int Post::nextPostId = 1001;

// Derived Class 1: StatusPost (Short update with hashtag)
class StatusPost : public Post {
protected:
    string hashtag;
public:
    StatusPost(const string& auth, const string& content, const string& tag)
        : Post(auth, content), hashtag(tag) {}

    double getEngagement() const override {
        return (likes * 1.0) + (shares * 2.0);
    }

    void display() const override {
        cout << "------------------------------------------\n";
        cout << "[STATUS #" << getPostId() << "] @" << getAuthor() << "\n";
        cout << text << " " << hashtag << "\n";
        printStats();
        cout << "------------------------------------------\n";
    }
};

// Derived Class 2: ArticlePost (Multilevel Inheritance: Post -> StatusPost -> ArticlePost)
class ArticlePost : public StatusPost {
private:
    string title;
    int readMinutes;
public:
    ArticlePost(const string& auth, const string& articleTitle, const string& content,
                const string& tag, int mins)
        : StatusPost(auth, content, tag), title(articleTitle), readMinutes(mins) {
        if (title.empty()) throw invalid_argument("Article title cannot be empty.");
        if (mins <= 0) throw invalid_argument("Read time must be at least 1 minute.");
    }

    double getEngagement() const override {
        // Long-form articles earn higher engagement weight
        return StatusPost::getEngagement() + (readMinutes * 1.5);
    }

    void display() const override {
        cout << "==========================================\n";
        cout << "[ARTICLE #" << getPostId() << "] @" << getAuthor()
             << " (" << readMinutes << " min read)\n";
        cout << "TITLE: " << title << "\n";
        cout << text << "\n" << hashtag << "\n";
        printStats();
        cout << "==========================================\n";
    }
};

// Derived Class 3: PollPost (Terminal-native interactive voting post)
class PollPost : public Post {
private:
    string optionA, optionB;
    int votesA, votesB;
public:
    PollPost(const string& auth, const string& question, const string& optA, const string& optB)
        : Post(auth, question), optionA(optA), optionB(optB), votesA(0), votesB(0) {
        if (optA.empty() || optB.empty()) {
            throw invalid_argument("Poll options cannot be empty.");
        }
    }

    void vote(int choice) {
        if (choice == 1) votesA++;
        else if (choice == 2) votesB++;
        else throw AppException("Invalid vote option! Choose 1 or 2.");
    }

    double getEngagement() const override {
        return (likes * 1.0) + (shares * 2.0) + ((votesA + votesB) * 1.5);
    }

    void display() const override {
        cout << "------------------------------------------\n";
        cout << "[POLL #" << getPostId() << "] @" << getAuthor() << "\n";
        cout << "Q: " << text << "\n";
        cout << "  (1) " << optionA << " -> " << votesA << " votes\n";
        cout << "  (2) " << optionB << " -> " << votesB << " votes\n";
        printStats();
        cout << "------------------------------------------\n";
    }
};

// 5. MANAGER CLASS (Composition, Association, Polymorphism, Smart Pointers)
class SocialApp {
private:
    vector<unique_ptr<User>> users; // SocialApp owns its users
    vector<unique_ptr<Post>> feed;  // SocialApp owns its posts
    User* currentUser = nullptr;    // Association: points to whoever is logged in

    User* findUser(const string& uname) {
        for (auto& u : users) {
            if (u->getUsername() == uname) return u.get();
        }
        return nullptr;
    }

    void seedDemoData() {
        registerUser("ruhit", "2nd Year CSE Student");
        login("ruhit");
        addStatusPost("Presenting our C++ OOP project today!", "#CPP #OOP");
        logout();

        registerUser("moon", "Tech & Coding Enthusiast");
        login("moon");
        addArticlePost(
            "Why Virtual Functions Matter",
            "In C++, a virtual function tells the compiler to use dynamic binding at runtime.\n"
            "Instead of checking post types with ugly if-else blocks, our feed simply calls\n"
            "post->display() and C++ automatically runs the right version for Status, Article, or Poll!",
            "#Programming", 3
        );
        addPollPost("Favorite OOP feature?", "Polymorphism", "Encapsulation");
        logout();
    }

public:
    SocialApp() { seedDemoData(); }

    bool isLoggedIn() { return currentUser != nullptr; }
    User* getCurrentUser() { return currentUser; }

    void registerUser(const string& uname, const string& bio) {
        unique_ptr<User> candidate;
        if (bio.empty()) candidate = make_unique<User>(uname);
        else candidate = make_unique<User>(uname, bio);

        for (auto& u : users) {
            if (*u == *candidate) { // Uses overloaded == operator
                throw AppException("Username already exists!");
            }
        }
        users.push_back(std::move(candidate));
    }

    void login(const string& uname) {
        User* u = findUser(uname);
        if (u == nullptr) throw AppException("User not found!");
        currentUser = u;
        cout << "Logged in as @" << currentUser->getUsername() << "\n";
    }

    void logout() {
        currentUser = nullptr;
    }

    void addStatusPost(const string& text, const string& tag) {
        feed.push_back(make_unique<StatusPost>(currentUser->getUsername(), text, tag));
        cout << "Status published!\n";
    }

    void addArticlePost(const string& title, const string& text, const string& tag, int mins) {
        feed.push_back(make_unique<ArticlePost>(currentUser->getUsername(), title, text, tag, mins));
        cout << "Article published!\n";
    }

    void addPollPost(const string& question, const string& optA, const string& optB) {
        feed.push_back(make_unique<PollPost>(currentUser->getUsername(), question, optA, optB));
        cout << "Poll published!\n";
    }

    // View Global Feed: One Post at a Time
    void openFeed() {
        if (feed.empty()) {
            cout << "No posts yet!\n";
            return;
        }
        int index = 0, act = -1;
        while (true) {
            cout << "\n=== GLOBAL FEED (Post " << (index + 1) << " of " << feed.size() << ") ===\n";
            feed[index]->display(); // Runtime Polymorphism

            // Check if current post is a PollPost so user can vote right in the terminal
            PollPost* poll = dynamic_cast<PollPost*>(feed[index].get());
            if (poll != nullptr) {
                cout << "[1] Like  [2] Share  [3] Next  [4] Vote in Poll  [0] Back: ";
            } else {
                cout << "[1] Like  [2] Share  [3] Next Post  [0] Back: ";
            }

            cin >> act;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (act == 0) break;
            else if (act == 1) { feed[index]->addLike(); cout << "Liked!\n"; }
            else if (act == 2) { feed[index]->addShare(); cout << "Shared!\n"; }
            else if (act == 3) {
                index = (index + 1) % feed.size();
            }
            else if (act == 4 && poll != nullptr) {
                int v;
                cout << "Vote for (1) or (2): ";
                cin >> v;
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                poll->vote(v);
                cout << "Vote recorded!\n";
            }
        }
    }

    // Compile-Time Polymorphism: Function Overloading
    void search(const string& author) {
        cout << "\n=== Posts by @" << author << " ===\n";
        for (auto& p : feed) {
            if (p->getAuthor().find(author) != string::npos) {
                p->display();
            }
        }
    }

    void search(int postId) {
        for (auto& p : feed) {
            if (p->getPostId() == postId) {
                p->display();
                return;
            }
        }
        cout << "Post ID not found.\n";
    }

    void showAllUsers() {
        cout << "\n=== ALL USERS ===\n";
        for (auto& u : users) {
            u->showProfile();
        }
    }
};

// 6. MAIN FUNCTION
int main() {
    SocialApp app;

    // Copy Constructor demo: one Post built from another
    StatusPost original("ruhit", "Copy constructor demo", "#OOP");
    original.addLike();
    StatusPost copy = original; // invokes Post's user-defined copy constructor
    cout << "\n=== COPY CONSTRUCTOR DEMO ===\n";
    original.display();
    cout << "Copied object (same content, fresh Post ID):\n";
    copy.display();

    int choice;

    while (true) {
        try {
            if (!app.isLoggedIn()) {
                cout << "\n=== MINI SOCIAL MEDIA (Demo: @ruhit | @moon) ===\n"
                     << "1. Login\n2. Register\n0. Exit\nChoice: ";
                if (!(cin >> choice)) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    continue;
                }
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                if (choice == 0) break;
                string uname, bio;
                if (choice == 1) {
                    cout << "Username: "; getline(cin, uname);
                    app.login(uname);
                } else if (choice == 2) {
                    cout << "New Username: "; getline(cin, uname);
                    cout << "Bio (leave blank for default): "; getline(cin, bio);
                    app.registerUser(uname, bio);
                    app.login(uname);
                }
            } else {
                cout << "\n=== DASHBOARD (@" << app.getCurrentUser()->getUsername() << ") ===\n"
                     << "1. Global Feed (One Post at a Time)\n"
                     << "2. Create Status Post\n"
                     << "3. Create Article Post\n"
                     << "4. Create Poll Post\n"
                     << "5. Search Posts by Author\n"
                     << "6. Search Post by ID\n"
                     << "7. Show All Users\n"
                     << "0. Logout\nChoice: ";
                if (!(cin >> choice)) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    continue;
                }
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                string text, tag, title, optA, optB, author;
                int mins;
                if (choice == 1) app.openFeed();
                else if (choice == 2) {
                    cout << "Status text: "; getline(cin, text);
                    cout << "Hashtag: "; getline(cin, tag);
                    app.addStatusPost(text, tag);
                } else if (choice == 3) {
                    cout << "Article Title: "; getline(cin, title);
                    cout << "Body (type END on a new line to finish):\n";
                    string line, fullBody = "";
                    while (getline(cin, line) && line != "END") {
                        if (!fullBody.empty()) fullBody += "\n";
                        fullBody += line;
                    }
                    cout << "Hashtag: "; getline(cin, tag);
                    cout << "Read time (mins): "; cin >> mins;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    app.addArticlePost(title, fullBody, tag, mins);
                }
                else if (choice == 4) {
                    cout << "Poll Question: "; getline(cin, text);
                    cout << "Option 1: "; getline(cin, optA);
                    cout << "Option 2: "; getline(cin, optB);
                    app.addPollPost(text, optA, optB);
                } else if (choice == 5) {
                    cout << "Author username: "; getline(cin, author);
                    app.search(author);
                } else if (choice == 6) {
                    int id;
                    cout << "Post ID: "; cin >> id;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    app.search(id);
                } else if (choice == 7) app.showAllUsers();
                else if (choice == 0) app.logout();
            }
        } catch (const exception& e) {
            cout << "[ERROR] " << e.what() << "\n";
        }
    }
    return 0;
}
