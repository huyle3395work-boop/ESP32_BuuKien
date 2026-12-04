<template>
  <div>
    <v-btn color="warning" @click="confirmOpen = true">Reset Counters</v-btn>
    <v-dialog v-model="confirmOpen" max-width="460">
      <v-card title="Reset Counters?">
        <v-card-text>Reset all five counters to zero? CSV history and processed parcel IDs will be kept.</v-card-text>
        <v-card-actions>
          <v-btn @click="confirmOpen = false">Cancel</v-btn>
          <v-btn color="warning" @click="confirmReset">Confirm Reset</v-btn>
        </v-card-actions>
      </v-card>
    </v-dialog>
  </div>
</template>
<script>
export default {
  data() { return { confirmOpen: false } },
  methods: {
    confirmReset() {
      const request_id = globalThis.crypto && globalThis.crypto.randomUUID
        ? globalThis.crypto.randomUUID()
        : 'reset-' + Date.now().toString(36) + '-' + Math.random().toString(36).slice(2)
      this.confirmOpen = false
      this.send({ topic: 'parcel/reset_counters', payload: { confirm: true, request_id } })
    }
  }
}
</script>
