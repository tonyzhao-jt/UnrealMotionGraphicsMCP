"""
UMGEditor - Stub module for Unreal Editor operations
Note: These features are currently disabled in the MCP server.
"""

class UMGEditor:
    def __init__(self, connection):
        self.connection = connection
    
    def refresh_asset_registry(self, paths=None):
        """Refresh Unreal's asset registry."""
        return {
            "success": False,
            "message": "UMGEditor features are currently disabled. This is a stub implementation."
        }
    
    def get_actors_in_level(self):
        """Get all actors in the current level."""
        return {
            "success": False,
            "message": "UMGEditor features are currently disabled. This is a stub implementation."
        }
    
    def spawn_actor(self, actor_type, name, location=None, rotation=None):
        """Spawn an actor in the level."""
        return {
            "success": False,
            "message": "UMGEditor features are currently disabled. This is a stub implementation."
        }
