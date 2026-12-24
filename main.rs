use std::collections::HashMap;
use std::fs::{self, File};
use std::io::{self, BufRead, BufReader, Write};
use std::path::Path;

#[derive(Debug, Clone, PartialEq)]
enum Priority {
    Low,
    Medium,
    High,
}

impl Priority {
    fn from_str(s: &str) -> Option<Priority> {
        match s.to_lowercase().as_str() {
            "low" => Some(Priority::Low),
            "medium" => Some(Priority::Medium),
            "high" => Some(Priority::High),
            _ => None,
        }
    }

    fn as_str(&self) -> &'static str {
        match self {
            Priority::Low => "low",
            Priority::Medium => "medium",
            Priority::High => "high",
        }
    }
}

#[derive(Debug, Clone)]
struct Task {
    id: u32,
    title: String,
    description: String,
    priority: Priority,
    completed: bool,
}

impl Task {
    fn new(id: u32, title: String, description: String, priority: Priority) -> Self {
        Task {
            id,
            title,
            description,
            priority,
            completed: false,
        }
    }

    fn serialize(&self) -> String {
        format!(
            "{}|{}|{}|{}|{}",
            self.id,
            self.title.replace('|', "\\|"),
            self.description.replace('|', "\\|"),
            self.priority.as_str(),
            self.completed
        )
    }

    fn deserialize(line: &str) -> Option<Task> {
        let parts: Vec<&str> = line.split('|').collect();
        if parts.len() != 5 {
            return None;
        }
        let id = parts[0].parse::<u32>().ok()?;
        let title = parts[1].replace("\\|", "|");
        let description = parts[2].replace("\\|", "|");
        let priority = Priority::from_str(parts[3])?;
        let completed = parts[4].parse::<bool>().ok()?;
        Some(Task {
            id,
            title,
            description,
            priority,
            completed,
        })
    }
}

struct TaskManager {
    tasks: HashMap<u32, Task>,
    next_id: u32,
}

impl TaskManager {
    fn new() -> Self {
        TaskManager {
            tasks: HashMap::new(),
            next_id: 1,
        }
    }

    fn add_task(&mut self, title: String, description: String, priority: Priority) -> u32 {
        let id = self.next_id;
        self.next_id += 1;
        let task = Task::new(id, title, description, priority);
        self.tasks.insert(id, task);
        id
    }

    fn complete_task(&mut self, id: u32) -> bool {
        if let Some(task) = self.tasks.get_mut(&id) {
            task.completed = true;
            true
        } else {
            false
        }
    }

    fn remove_task(&mut self, id: u32) -> bool {
        self.tasks.remove(&id).is_some()
    }

    fn list_tasks(&self, filter: Option<&Priority>) -> Vec<&Task> {
        let mut result: Vec<&Task> = self
            .tasks
            .values()
            .filter(|t| filter.map_or(true, |p| &t.priority == p))
            .collect();
        result.sort_by(|a, b| {
            b.priority
                .as_str()
                .cmp(a.priority.as_str())
                .then(a.id.cmp(&b.id))
        });
        result
    }

    fn save(&self, path: &str) -> io::Result<()> {
        let mut file = File::create(path)?;
        writeln!(file, "{}", self.next_id)?;
        for task in self.tasks.values() {
            writeln!(file, "{}", task.serialize())?;
        }
        Ok(())
    }

    fn load(path: &str) -> io::Result<Self> {
        let file = File::open(path)?;
        let reader = BufReader::new(file);
        let mut lines = reader.lines();
        let mut manager = TaskManager::new();

        if let Some(Ok(first_line)) = lines.next() {
            manager.next_id = first_line.parse::<u32>().unwrap_or(1);
        }

        for line in lines {
            let line = line?;
            if let Some(task) = Task::deserialize(&line) {
                manager.tasks.insert(task.id, task);
            }
        }
        Ok(manager)
    }
}

fn parse_command(input: &str) -> Vec<String> {
    input
        .split_whitespace()
        .map(|s| s.to_string())
        .collect()
}

fn main() {
    let path = "tasks.db";
    let mut manager = if Path::new(path).exists() {
        TaskManager::load(path).unwrap_or_else(|_| TaskManager::new())
    } else {
        TaskManager::new()
    };

    println!("Simple Task Manager (Rust)");
    println!("Commands: add <title> <desc> <low|medium|high>, list [low|medium|high],");
    println!("          complete <id>, remove <id>, save, quit");

    loop {
        print!("> ");
        io::stdout().flush().unwrap();

        let mut input = String::new();
        if io::stdin().read_line(&mut input).is_err() {
            break;
        }
        let args = parse_command(input.trim());
        if args.is_empty() {
            continue;
        }

        match args[0].as_str() {
            "add" => {
                if args.len() < 4 {
                    println!("Usage: add <title> <desc> <priority>");
                    continue;
                }
                let title = args[1].clone();
                let desc = args[2].clone();
                let priority = match Priority::from_str(&args[3]) {
                    Some(p) => p,
                    None => {
                        println!("Invalid priority");
                        continue;
                    }
                };
                let id = manager.add_task(title, desc, priority);
                println!("Added task #{}", id);
            }
            "list" => {
                let filter = args.get(1).and_then(|s| Priority::from_str(s));
                let tasks = manager.list_tasks(filter.as_ref());
                if tasks.is_empty() {
                    println!("No tasks.");
                } else {
                    for t in tasks {
                        let status = if t.completed { "[x]" } else { "[ ]" };
                        println!(
                            "{} #{} [{}] {} - {}",
                            status,
                            t.id,
                            t.priority.as_str(),
                            t.title,
                            t.description
                        );
                    }
                }
            }
            "complete" => {
                if let Some(id) = args.get(1).and_then(|s| s.parse::<u32>().ok()) {
                    if manager.complete_task(id) {
                        println!("Completed task #{}", id);
                    } else {
                        println!("Task not found");
                    }
                }
            }
            "remove" => {
                if let Some(id) = args.get(1).and_then(|s| s.parse::<u32>().ok()) {
                    if manager.remove_task(id) {
                        println!("Removed task #{}", id);
                    } else {
                        println!("Task not found");
                    }
                }
            }
            "save" => match manager.save(path) {
                Ok(_) => println!("Saved to {}", path),
                Err(e) => println!("Save error: {}", e),
            },
            "quit" => {
                let _ = manager.save(path);
                println!("Goodbye!");
                break;
            }
            _ => println!("Unknown command"),
        }
    }
}