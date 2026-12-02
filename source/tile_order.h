/* Header indicators keep distinct layout slots. All other selected items use
   their list order, across rows and pages. Device IDs are stable within a profile. */
static int tileVisible(const Profile*p,int k){
 if(k>=METRICS)return k-METRICS<p->count&&p->devices[k-METRICS].enabled;
 return k>=0&&k<JOBSTATE&&(p->visible&bit(k));
}
static int tileCount(const Profile*p){
 int count=0;
 for(int k=0;k<METRICS+p->count;k++)count+=tileVisible(p,k)!=0;
 return count;
}
static int tileKey(const Profile*p,int nth){
 for(int i=0;i<p->orderCount;i++){
    int k=p->order[i];if(tileVisible(p,k)&&!nth--)return k;
 }
 for(int k=0;k<METRICS+p->count;k++){
    if(!tileVisible(p,k))continue;
    int present=0;
    for(int i=0;i<p->orderCount;i++)if(p->order[i]==k){present=1;break;}
    if(!present&&!nth--)return k;
 }
 return -1;
}
static int catalogReorderable(int key){
 return key>=0&&(key<JOBSTATE||key>=METRICS);
}

static int*catalogOrder(const Profile*p,int*count){
 int capacity=METRICS+p->count;*count=0;
 int*order=malloc((size_t)capacity*sizeof(int));
 unsigned char*seen=calloc(capacity,1);
 if(!order||!seen){free(order);free(seen);return NULL;}
 for(int i=0;i<p->orderCount;i++){
    int key=p->order[i];
    if(key>=0&&key<capacity&&catalogReorderable(key)&&!seen[key]){
        order[(*count)++]=key;seen[key]=1;
    }
 }
 for(int k=0;k<capacity;k++)if(catalogReorderable(k)&&!seen[k])order[(*count)++]=k;
 free(seen);return order;
}

static int moveCatalogItem(Profile*p,int key,int target){
 if(key==target||!catalogReorderable(key)||!catalogReorderable(target))return 0;
 int count=0,*order=catalogOrder(p,&count),from=-1,to=-1;if(!order)return 0;
 for(int i=0;i<count;i++){
    if(order[i]==key)from=i;
    if(order[i]==target)to=i;
 }
 if(from<0||to<0){free(order);return 0;}
 int step=from<to?1:-1;
 for(int i=from;i!=to;i+=step)order[i]=order[i+step];
 order[to]=key;free(p->order);p->order=order;p->orderCount=count;return 1;
}
