import socket
import json
import tkinter as tk
from tkinter import ttk, messagebox, scrolledtext
from datetime import datetime, timedelta
import threading

class CalendarClient:
    def __init__(self, host='localhost', port=8888):
        self.host = host
        self.port = port
        self.socket = None
        
    def connect(self):
        """Establish connection to C backend"""
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.connect((self.host, self.port))
            return True
        except Exception as e:
            print(f"Connection error: {e}")
            return False
    
    def send_command(self, command):
        """Send command and receive response"""
        try:
            if not self.socket:
                if not self.connect():
                    return {"status": "error", "message": "Cannot connect to server"}
            
            self.socket.sendall(command.encode())
            response = self.socket.recv(40960).decode()
            return json.loads(response)
        except Exception as e:
            print(f"Command error: {e}")
            self.socket = None
            return {"status": "error", "message": str(e)}
    
    def add_event(self, title, description, start, end, priority):
        """Add new event"""
        cmd = f"ADD|{title}|{description}|{start}|{end}|{priority}"
        return self.send_command(cmd)
    
    def delete_event(self, event_id):
        """Delete event by ID"""
        cmd = f"DELETE|{event_id}"
        return self.send_command(cmd)
    
    def modify_event(self, event_id, title, description, start, end, priority):
        """Modify existing event"""
        cmd = f"MODIFY|{event_id}|{title}|{description}|{start}|{end}|{priority}"
        return self.send_command(cmd)
    
    def search_event(self, event_id):
        """Search for event by ID"""
        cmd = f"SEARCH|{event_id}"
        return self.send_command(cmd)
    
    def get_all_events(self):
        """Get all events sorted chronologically"""
        return self.send_command("GETALL")
    
    def get_conflicts(self, event_id):
        """Get conflicting events"""
        cmd = f"CONFLICTS|{event_id}"
        return self.send_command(cmd)
    
    def get_next_event(self):
        """Get next upcoming event"""
        return self.send_command("NEXT")
    
    def undo(self):
        """Undo last operation"""
        return self.send_command("UNDO")
    
    def suggest_slots(self, start, end, duration):
        """Suggest free time slots"""
        cmd = f"SUGGEST|{start}|{end}|{duration}"
        return self.send_command(cmd)
    
    def close(self):
        """Close connection"""
        if self.socket:
            self.socket.close()

class CalendarGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("Intelligent Calendar System")
        self.root.geometry("1200x800")
        
        self.client = CalendarClient()
        
        # Color scheme
        self.bg_color = "#f0f0f0"
        self.accent_color = "#4CAF50"
        self.conflict_color = "#f44336"
        
        self.setup_ui()
        self.refresh_events()
        
        # Auto-refresh every 5 seconds
        self.auto_refresh()
    
    def setup_ui(self):
        """Setup user interface"""
        # Main container
        main_frame = ttk.Frame(self.root, padding="10")
        main_frame.grid(row=0, column=0, sticky=(tk.W, tk.E, tk.N, tk.S))
        
        # Configure grid weights
        self.root.columnconfigure(0, weight=1)
        self.root.rowconfigure(0, weight=1)
        main_frame.columnconfigure(1, weight=1)
        main_frame.rowconfigure(1, weight=1)
        
        # Title
        title_label = ttk.Label(main_frame, text="📅 Intelligent Calendar", 
                                font=('Arial', 18, 'bold'))
        title_label.grid(row=0, column=0, columnspan=2, pady=10)
        
        # Left Panel - Controls
        control_frame = ttk.LabelFrame(main_frame, text="Controls", padding="10")
        control_frame.grid(row=1, column=0, sticky=(tk.N, tk.S, tk.W), padx=(0, 10))
        
        # Add Event Section
        ttk.Label(control_frame, text="Event Title:", font=('Arial', 10, 'bold')).grid(row=0, column=0, sticky=tk.W, pady=5)
        self.title_entry = ttk.Entry(control_frame, width=30)
        self.title_entry.grid(row=1, column=0, pady=5)
        
        ttk.Label(control_frame, text="Description:", font=('Arial', 10, 'bold')).grid(row=2, column=0, sticky=tk.W, pady=5)
        self.desc_entry = ttk.Entry(control_frame, width=30)
        self.desc_entry.grid(row=3, column=0, pady=5)
        
        ttk.Label(control_frame, text="Start (YYYY-MM-DD HH:MM:SS):", font=('Arial', 10, 'bold')).grid(row=4, column=0, sticky=tk.W, pady=5)
        self.start_entry = ttk.Entry(control_frame, width=30)
        self.start_entry.insert(0, datetime.now().strftime("%Y-%m-%d %H:%M:%S"))
        self.start_entry.grid(row=5, column=0, pady=5)
        
        ttk.Label(control_frame, text="End (YYYY-MM-DD HH:MM:SS):", font=('Arial', 10, 'bold')).grid(row=6, column=0, sticky=tk.W, pady=5)
        self.end_entry = ttk.Entry(control_frame, width=30)
        end_time = datetime.now() + timedelta(hours=1)
        self.end_entry.insert(0, end_time.strftime("%Y-%m-%d %H:%M:%S"))
        self.end_entry.grid(row=7, column=0, pady=5)
        
        ttk.Label(control_frame, text="Priority (1-5):", font=('Arial', 10, 'bold')).grid(row=8, column=0, sticky=tk.W, pady=5)
        self.priority_var = tk.IntVar(value=3)
        priority_spin = ttk.Spinbox(control_frame, from_=1, to=5, textvariable=self.priority_var, width=28)
        priority_spin.grid(row=9, column=0, pady=5)
        
        # Buttons
        btn_frame = ttk.Frame(control_frame)
        btn_frame.grid(row=10, column=0, pady=10)
        
        ttk.Button(btn_frame, text="➕ Add Event", command=self.add_event).grid(row=0, column=0, padx=5)
        ttk.Button(btn_frame, text="🔄 Refresh", command=self.refresh_events).grid(row=0, column=1, padx=5)
        ttk.Button(btn_frame, text="↩️ Undo", command=self.undo_operation).grid(row=1, column=0, padx=5, pady=5)
        ttk.Button(btn_frame, text="🔍 Find Slots", command=self.find_slots).grid(row=1, column=1, padx=5, pady=5)
        
        # Next Event Display
        next_frame = ttk.LabelFrame(control_frame, text="⏰ Next Event", padding="10")
        next_frame.grid(row=11, column=0, pady=10, sticky=(tk.W, tk.E))
        
        self.next_event_label = ttk.Label(next_frame, text="No upcoming events", 
                                          font=('Arial', 9), wraplength=250)
        self.next_event_label.pack()
        
        # Right Panel - Event List
        list_frame = ttk.LabelFrame(main_frame, text="Events (Chronological)", padding="10")
        list_frame.grid(row=1, column=1, sticky=(tk.N, tk.S, tk.E, tk.W))
        list_frame.columnconfigure(0, weight=1)
        list_frame.rowconfigure(0, weight=1)
        
        # Treeview for events
        columns = ('ID', 'Title', 'Start', 'End', 'Priority', 'Conflicts')
        self.tree = ttk.Treeview(list_frame, columns=columns, show='headings', height=20)
        
        self.tree.heading('ID', text='ID')
        self.tree.heading('Title', text='Title')
        self.tree.heading('Start', text='Start Time')
        self.tree.heading('End', text='End Time')
        self.tree.heading('Priority', text='Priority')
        self.tree.heading('Conflicts', text='Conflicts')
        
        self.tree.column('ID', width=50)
        self.tree.column('Title', width=200)
        self.tree.column('Start', width=150)
        self.tree.column('End', width=150)
        self.tree.column('Priority', width=80)
        self.tree.column('Conflicts', width=100)
        
        # Scrollbar
        scrollbar = ttk.Scrollbar(list_frame, orient=tk.VERTICAL, command=self.tree.yview)
        self.tree.configure(yscroll=scrollbar.set)
        
        self.tree.grid(row=0, column=0, sticky=(tk.N, tk.S, tk.E, tk.W))
        scrollbar.grid(row=0, column=1, sticky=(tk.N, tk.S))
        
        # Context menu
        self.tree.bind('<Button-3>', self.show_context_menu)
        self.tree.bind('<Double-1>', self.show_event_details)
        
        # Status bar
        self.status_var = tk.StringVar(value="Ready")
        status_bar = ttk.Label(main_frame, textvariable=self.status_var, relief=tk.SUNKEN)
        status_bar.grid(row=2, column=0, columnspan=2, sticky=(tk.W, tk.E), pady=(10, 0))
    
    def add_event(self):
        """Add new event"""
        title = self.title_entry.get()
        desc = self.desc_entry.get()
        start = self.start_entry.get()
        end = self.end_entry.get()
        priority = self.priority_var.get()
        
        if not title or not start or not end:
            messagebox.showwarning("Input Error", "Please fill all required fields")
            return
        
        response = self.client.add_event(title, desc, start, end, priority)
        
        if response['status'] == 'success':
            self.status_var.set(f"✓ Event added: ID {response['data']['event_id']}")
            self.clear_inputs()
            self.refresh_events()
        else:
            messagebox.showerror("Error", response['message'])
    
    def clear_inputs(self):
        """Clear input fields"""
        self.title_entry.delete(0, tk.END)
        self.desc_entry.delete(0, tk.END)
    
    def refresh_events(self):
        """Refresh event list"""
        # Clear tree
        for item in self.tree.get_children():
            self.tree.delete(item)
        
        # Get all events
        response = self.client.get_all_events()
        
        if response['status'] == 'success' and response['data']:
            for event in response['data']:
                # Check conflicts
                conflict_response = self.client.get_conflicts(event['id'])
                conflict_count = len(conflict_response['data']) if conflict_response['data'] else 0
                
                # Insert into tree
                values = (
                    event['id'],
                    event['title'],
                    event['start'],
                    event['end'],
                    event['priority'],
                    f"⚠️ {conflict_count}" if conflict_count > 0 else "✓"
                )
                
                item = self.tree.insert('', tk.END, values=values)
                
                # Highlight conflicts in red
                if conflict_count > 0:
                    self.tree.item(item, tags=('conflict',))
            
            self.tree.tag_configure('conflict', background='#ffcccc')
            self.status_var.set(f"Loaded {len(response['data'])} events")
        
        # Update next event
        self.update_next_event()
    
    def update_next_event(self):
        """Update next event display"""
        response = self.client.get_next_event()
        
        if response['status'] == 'success' and response['data']:
            event = response['data']
            text = f"📌 {event['title']}\n🕒 {event['start']}"
            self.next_event_label.config(text=text, foreground='green')
        else:
            self.next_event_label.config(text="No upcoming events", foreground='gray')
    
    def show_context_menu(self, event):
        """Show right-click context menu"""
        item = self.tree.identify_row(event.y)
        if not item:
            return
        
        self.tree.selection_set(item)
        
        menu = tk.Menu(self.root, tearoff=0)
        menu.add_command(label="View Details", command=self.show_event_details)
        menu.add_command(label="Delete Event", command=self.delete_selected_event)
        menu.add_command(label="Check Conflicts", command=self.show_conflicts)
        
        menu.post(event.x_root, event.y_root)
    
    def show_event_details(self, event=None):
        """Show detailed event information"""
        selected = self.tree.selection()
        if not selected:
            return
        
        event_id = self.tree.item(selected[0])['values'][0]
        response = self.client.search_event(event_id)
        
        if response['status'] == 'success' and response['data']:
            event = response['data']
            details = f"""
Event Details:
─────────────────
ID: {event['id']}
Title: {event['title']}
Description: {event['description']}
Start: {event['start']}
End: {event['end']}
Priority: {event['priority']}
            """
            messagebox.showinfo("Event Details", details)
    
    def delete_selected_event(self):
        """Delete selected event"""
        selected = self.tree.selection()
        if not selected:
            return
        
        event_id = self.tree.item(selected[0])['values'][0]
        
        if messagebox.askyesno("Confirm Delete", f"Delete event ID {event_id}?"):
            response = self.client.delete_event(event_id)
            
            if response['status'] == 'success':
                self.status_var.set(f"✓ Event {event_id} deleted")
                self.refresh_events()
            else:
                messagebox.showerror("Error", response['message'])
    
    def show_conflicts(self):
        """Show conflicts for selected event"""
        selected = self.tree.selection()
        if not selected:
            return
        
        event_id = self.tree.item(selected[0])['values'][0]
        response = self.client.get_conflicts(event_id)
        
        if response['status'] == 'success':
            if response['data']:
                conflicts_text = "Conflicting Events:\n" + "─"*40 + "\n"
                for event in response['data']:
                    conflicts_text += f"\n• {event['title']}\n  {event['start']} - {event['end']}\n"
                messagebox.showwarning("Conflicts Detected", conflicts_text)
            else:
                messagebox.showinfo("No Conflicts", "This event has no conflicts!")
    
    def undo_operation(self):
        """Undo last operation"""
        response = self.client.undo()
        
        if response['status'] == 'success':
            self.status_var.set("✓ Operation undone")
            self.refresh_events()
        else:
            messagebox.showinfo("Undo", response['message'])
    
    def find_slots(self):
        """Find free time slots"""
        # Create dialog
        dialog = tk.Toplevel(self.root)
        dialog.title("Find Free Slots")
        dialog.geometry("400x300")
        
        ttk.Label(dialog, text="Start Date/Time:", font=('Arial', 10, 'bold')).pack(pady=5)
        start_entry = ttk.Entry(dialog, width=30)
        start_entry.insert(0, datetime.now().strftime("%Y-%m-%d %H:%M:%S"))
        start_entry.pack(pady=5)
        
        ttk.Label(dialog, text="End Date/Time:", font=('Arial', 10, 'bold')).pack(pady=5)
        end_entry = ttk.Entry(dialog, width=30)
        end_time = datetime.now() + timedelta(days=7)
        end_entry.insert(0, end_time.strftime("%Y-%m-%d %H:%M:%S"))
        end_entry.pack(pady=5)
        
        ttk.Label(dialog, text="Duration (minutes):", font=('Arial', 10, 'bold')).pack(pady=5)
        duration_var = tk.IntVar(value=60)
        duration_spin = ttk.Spinbox(dialog, from_=15, to=480, increment=15, 
                                     textvariable=duration_var, width=28)
        duration_spin.pack(pady=5)
        
        def search_slots():
            start = start_entry.get()
            end = end_entry.get()
            duration = duration_var.get()
            
            response = self.client.suggest_slots(start, end, duration)
            
            if response['status'] == 'success' and response['data']:
                slots_text = f"Found {len(response['data'])} free slots:\n" + "─"*40 + "\n"
                for slot in response['data']:
                    slots_text += f"\n🕒 {slot['start']}\n   to {slot['end']}\n"
                messagebox.showinfo("Free Slots", slots_text)
            else:
                messagebox.showinfo("No Slots", "No free slots found in this range")
            
            dialog.destroy()
        
        ttk.Button(dialog, text="Search", command=search_slots).pack(pady=20)
    
    def auto_refresh(self):
        """Auto-refresh events every 5 seconds"""
        self.refresh_events()
        self.root.after(5000, self.auto_refresh)
    
    def on_closing(self):
        """Handle window closing"""
        self.client.close()
        self.root.destroy()

def main():
    root = tk.Tk()
    app = CalendarGUI(root)
    root.protocol("WM_DELETE_WINDOW", app.on_closing)
    root.mainloop()

if __name__ == "__main__":
    main()