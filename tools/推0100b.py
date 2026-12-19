import sys
from dulwich import porcelain
from dulwich.repo import Repo
WORK = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2\.gitrepo10"
URL = "https://%s@github.com/lzm-Python/bl-lang.git" % sys.argv[1]
repo = Repo(WORK)
porcelain.push(repo, URL, "refs/heads/main:refs/heads/main")
print("pushed", repo.head().decode())
