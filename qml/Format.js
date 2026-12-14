.pragma library

function verdict(value) {
    return value === "INCOMPLETE" ? "INCOMPLET" : value === "PENDING" ? "EN ATTENTE" : value
}

function status(value) {
    const labels = {
        "STARTING": "Préparation", "RUNNING": "En cours", "HOLD": "HOLD",
        "STOP_REQUESTED": "Arrêt demandé", "UNKNOWN": "État inconnu",
        "COMPLETED": "Terminé", "INTERRUPTED": "Interrompu", "INCOMPLETE": "Incomplet"
    }
    return labels[value] || value
}
