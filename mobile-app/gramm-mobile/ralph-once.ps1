# Same behavior as ralph-once.sh — run from PowerShell: .\ralph-once.ps1
$prompt = "@PRD.md @progress.txt " +
    "1. Read the PRD and progress file. " +
    "2. Find the next incomplete task and implement it. " +
    "3. Commit your changes. " +
    "4. Update progress.txt with what you did. " +
    "ONLY DO ONE TASK AT A TIME."

claude --permission-mode acceptEdits $prompt
