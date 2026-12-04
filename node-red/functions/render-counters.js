const v = msg.payload;
const value = x => ({ payload: v.ready ? x : '--' });
return [
    value(v.counts.LIGHT),
    value(v.counts.NORMAL),
    value(v.counts.OVERLOAD),
    value(v.total),
    { payload: v.currentBin },
    { payload: v.health }
];
