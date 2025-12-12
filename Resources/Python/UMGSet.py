# UMGSet.py

import json
from typing import Dict, Any, List

class UMGSet:
    def __init__(self, client):
        self.client = client

    def set_widget_properties(self, asset_path: str, widget_name: str, properties: Dict[str, Any]) -> Dict[str, Any]:
        """Sets one or more properties on a specific widget."""
        # Send properties as a raw dictionary, not a string, so C++ can parse it as an Object
        params = {"widget_name": widget_name, "properties": properties}
        if asset_path:
            params["asset_path"] = asset_path
        return self.client.send_command("set_widget_properties", params)

    def create_widget(self, asset_path: str, parent_name: str, widget_type: str, widget_name: str) -> Dict[str, Any]:
        """Creates a new widget and attaches it to a parent."""
        params = {
            "parent_name": parent_name,
            "widget_type": widget_type,
            "new_widget_name": widget_name # C++ expects 'new_widget_name'
        }
        if asset_path:
            params["asset_path"] = asset_path
        return self.client.send_command("create_widget", params)

    def delete_widget(self, asset_path: str, widget_name: str) -> Dict[str, Any]:
        """Deletes a widget from the UMG asset."""
        params = {"widget_name": widget_name}
        if asset_path:
            params["asset_path"] = asset_path
        return self.client.send_command("delete_widget", params)

    def reparent_widget(self, asset_path: str, widget_name: str, new_parent_name: str) -> Dict[str, Any]:
        """Moves a widget to be a child of a different parent."""
        params = {"widget_name": widget_name, "new_parent_name": new_parent_name}
        if asset_path:
            params["asset_path"] = asset_path
        return self.client.send_command("reparent_widget", params)

    def save_asset(self, asset_path: str) -> Dict[str, Any]:
        """Saves the UMG asset."""
        params = {}
        if asset_path:
            params["asset_path"] = asset_path
        return self.client.send_command("save_asset", params)
    
    def clear_canvas(self, asset_path: str, canvas_name: str = "RootWidget") -> Dict[str, Any]:
        """
        Clear canvas by applying an empty widget tree.
        
        For synthetic data generation, we want a completely clean slate each time.
        This uses apply_json_to_umg to rebuild the entire widget blueprint with 
        just an empty root canvas, which is perfect for:
        - Starting fresh for each layout generation
        - Avoiding orphan widgets from failed deletions  
        - Single atomic operation
        
        NOTE: apply_json_to_umg is async, so there's a small delay before the
        asset is ready for new operations.
        
        Args:
            asset_path: Path to the UMG asset
            canvas_name: Name of the root canvas (default: "RootWidget")
            
        Returns:
            Dict with status indicating success or error
            
        Example:
            >>> umg_set = UMGSet(connection)
            >>> result = umg_set.clear_canvas("/Game/UI/GeneratedMenu_WBP")
            >>> # Now canvas is completely empty, ready for new widgets
        """
        import time
        from UMGFileTransformation import UMGFileTransformation
        
        # Create minimal empty widget tree structure
        # This will completely replace the widget blueprint with just an empty canvas
        empty_tree = {
            "widget_name": canvas_name,
            "widget_class": "/Script/UMG.CanvasPanel",
            "children": []
        }
        
        trans_client = UMGFileTransformation(self.client)
        result = trans_client.apply_json_to_umg(asset_path, empty_tree)
        
        # C++ returns 'success' (bool) field, not 'status' (string)
        # Transform to standard format expected by pipeline
        if result.get("success") == True or result.get("status") == "success":
            # Wait for async asset rebuild to complete
            # apply_json_to_umg dispatches to game thread and returns immediately
            # We need to wait for the blueprint reconstruction to finish
            time.sleep(0.5)  # 500ms should be enough for empty tree
            
            return {
                "status": "success",
                "result": {
                    "data": {
                        "message": "Canvas cleared - ready for new layout",
                        "method": "apply_empty_tree"
                    }
                }
            }
        else:
            error_msg = result.get("error", "Failed to apply empty tree")
            return {
                "status": "error", 
                "error": error_msg
            }