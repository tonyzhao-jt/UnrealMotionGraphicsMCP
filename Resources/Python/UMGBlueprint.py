"""
UMGBlueprint - Stub module for Blueprint operations
Note: These features are currently disabled in the MCP server.
"""

class UMGBlueprint:
    def __init__(self, connection):
        self.connection = connection
    
    def create_blueprint(self, name, parent_class="AActor"):
        """Create a new Blueprint asset."""
        return {
            "success": False,
            "message": "UMGBlueprint features are currently disabled. This is a stub implementation."
        }
    
    def compile_blueprint(self, blueprint_name):
        """Compile a Blueprint."""
        return {
            "success": False,
            "message": "UMGBlueprint features are currently disabled. This is a stub implementation."
        }
